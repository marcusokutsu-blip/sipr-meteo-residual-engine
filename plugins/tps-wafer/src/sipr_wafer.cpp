#include "sipr_wafer.h"

#include "sipr_residual.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr double kOff = 1.0 + 1e-9;

enum GageId { kWidth = 0, kGap = 1, kThick = 2, kNone = 3 };

struct Equated {
    bool recorded = false;
    double signed_tol = 0.0;
    double abs_tol = 0.0;
    bool off = false;
    bool wall = false;
};

struct WaferResult {
    char id[24] = {};
    int row = 0;
    int bay = 0;
    double station_m = 0.0;
    double clock_deg = 0.0;
    double flights_flown = 0.0;
    Equated width;
    Equated gap;
    Equated thick;
    GageId governing = kNone;
    double runs = 0.0;
    double recon = 1.0;
    double cycle_left = 1.0;
    double withheld = 0.0;
    int contractive = 1;
    int disposition = SIPR_OPERATIONAL;
    bool off_spec = false;
    SiprGage width_gage{};
    SiprGage gap_gage{};
    SiprGage thick_gage{};
};

bool finite_gage(const SiprGage& gage) {
    if (!gage.recorded) {
        return true;
    }
    return std::isfinite(gage.current) && std::isfinite(gage.nominal) &&
           std::isfinite(gage.tol_plus) && std::isfinite(gage.tol_minus);
}

Equated equate_gage(const SiprGage& gage) {
    Equated out;
    if (!gage.recorded) {
        return out;
    }
    out.recorded = true;
    const double tol = gage.current >= gage.nominal ? gage.tol_plus : gage.tol_minus;
    if (!(tol > 0.0) || !std::isfinite(tol)) {
        out.off = true;
        out.wall = true;
        out.abs_tol = 1.0;
        out.signed_tol = gage.current >= gage.nominal ? 1.0 : -1.0;
        return out;
    }
    out.signed_tol = (gage.current - gage.nominal) / tol;
    out.abs_tol = std::abs(out.signed_tol);
    out.wall = out.abs_tol >= 1.0 - 1e-12;
    out.off = out.abs_tol > kOff;
    return out;
}

double clamp01(double value) {
    if (value < 0.0) {
        return 0.0;
    }
    if (value > 1.0) {
        return 1.0;
    }
    return value;
}

const char* gage_name(GageId id) {
    switch (id) {
    case kWidth:
        return "width";
    case kGap:
        return "gap";
    case kThick:
        return "thickness";
    case kNone:
        return "none";
    }
    return "none";
}

const char* side_word(GageId id, double signed_tol) {
    if (std::abs(signed_tol) <= 1e-9) {
        return "nominal";
    }
    const bool over = signed_tol > 0.0;
    switch (id) {
    case kWidth:
        return over ? "wide" : "narrow";
    case kGap:
        return over ? "open" : "closed";
    case kThick:
        return over ? "thick" : "thin";
    case kNone:
        return over ? "over" : "under";
    }
    return over ? "over" : "under";
}

const char* hand_name(double clock_deg) {
    if (std::abs(clock_deg) < 8.0) {
        return "belly";
    }
    return clock_deg > 0.0 ? "starboard" : "port";
}

const char* disposition_name(int disposition) {
    switch (disposition) {
    case SIPR_REPLACE_NOW:
        return "IMMEDIATE REPLACEMENT";
    case SIPR_RUNS_5:
        return "5 RUNS LEFT";
    case SIPR_RUNS_10:
        return "10 RUNS LEFT";
    default:
        return "OPERATIONAL";
    }
}

int bucket_of(double runs, bool off_spec, bool on_wall, int contractive) {
    if (off_spec || on_wall || !contractive || runs <= 0.05) {
        return SIPR_REPLACE_NOW;
    }
    if (runs <= 5.05) {
        return SIPR_RUNS_5;
    }
    if (runs <= 10.05) {
        return SIPR_RUNS_10;
    }
    return SIPR_OPERATIONAL;
}

bool worse_ship(int a, int b) { return a > b; }

}  // namespace

struct SiprShipScan {
    sipr::ResidualParams params;
    double design_runs = 100.0;
    double energy0 = 1.0;
    double energy_min = 0.15;
    double seat_dt = 0.1;
    std::vector<WaferResult> wafers;
};

void sipr_life_params_default(SiprLifeParams* params) {
    if (!params) {
        return;
    }
    params->chi_k = 0.25;
    params->c_bmo = 0.5;
    params->partner_enabled = 1;
    params->safety_wall = 1.0;
    params->design_runs = 100.0;
    params->energy0 = 1.0;
    params->energy_min = 0.15;
    params->seat_dt = 0.1;
}

SiprShipScan* sipr_ship_scan_create(const SiprLifeParams* params) {
    SiprLifeParams fallback;
    if (!params) {
        sipr_life_params_default(&fallback);
        params = &fallback;
    }
    auto* scan = new SiprShipScan();
    scan->params.chi_k = params->chi_k;
    scan->params.c_bmo = params->c_bmo;
    scan->params.partner_enabled = params->partner_enabled != 0;
    scan->params.safety_wall = params->safety_wall;
    scan->design_runs = std::max(params->design_runs, 0.0);
    scan->energy0 = params->energy0;
    scan->energy_min = params->energy_min;
    scan->seat_dt = params->seat_dt;
    if (!(scan->energy0 > scan->energy_min)) {
        scan->energy0 = scan->energy_min + 1.0;
    }
    return scan;
}

void sipr_ship_scan_reset(SiprShipScan* scan) {
    if (scan) {
        scan->wafers.clear();
    }
}

int sipr_ship_scan_push(SiprShipScan* scan, const SiprWaferSeat* seat) {
    if (!scan || !seat) {
        return -1;
    }
    if (seat->wafer_id[0] == '\0') {
        return -1;
    }
    if (!seat->width.recorded) {
        return -1;
    }
    if (!std::isfinite(seat->station_m) || !std::isfinite(seat->clock_deg) ||
        !std::isfinite(seat->flights_flown) || !finite_gage(seat->width) || !finite_gage(seat->gap) ||
        !finite_gage(seat->thickness)) {
        return -1;
    }

    WaferResult wafer;
    for (std::size_t i = 0; i + 1 < sizeof(wafer.id); ++i) {
        wafer.id[i] = seat->wafer_id[i];
        if (seat->wafer_id[i] == '\0') {
            break;
        }
    }
    wafer.row = seat->row;
    wafer.bay = seat->bay;
    wafer.station_m = seat->station_m;
    wafer.clock_deg = seat->clock_deg;
    wafer.flights_flown = std::max(seat->flights_flown, 0.0);
    wafer.width = equate_gage(seat->width);
    wafer.gap = equate_gage(seat->gap);
    wafer.thick = equate_gage(seat->thickness);
    wafer.width_gage = seat->width;
    wafer.gap_gage = seat->gap;
    wafer.thick_gage = seat->thickness;

    const Equated* gages[3] = {&wafer.width, &wafer.gap, &wafer.thick};
    double worst_abs = -1.0;
    for (int i = 0; i < 3; ++i) {
        if (!gages[i]->recorded) {
            continue;
        }
        if (gages[i]->abs_tol > worst_abs) {
            worst_abs = gages[i]->abs_tol;
            wafer.governing = static_cast<GageId>(i);
        }
        wafer.off_spec = wafer.off_spec || gages[i]->off;
    }

    auto token_from = [](const Equated& equated, sipr::MapIndex map) {
        if (!equated.recorded) {
            return sipr::ResidualToken::make(0.0, 0.0, 0.0, map);
        }
        const double g = equated.wall ? 1.0 : clamp01(equated.abs_tol);
        return sipr::ResidualToken::make(equated.abs_tol, 0.0, g, map);
    };

    sipr::ResidualToken tok_id = token_from(wafer.width, sipr::MapIndex::Id);
    sipr::ResidualToken tok_c = token_from(wafer.gap, sipr::MapIndex::C);
    sipr::ResidualToken tok_tau = token_from(wafer.thick, sipr::MapIndex::Tau);
    const double r_tc = 0.5 * (tok_id.model_r + tok_c.model_r);
    const double g_tc = std::max(tok_id.gradient_g, std::max(tok_c.gradient_g, tok_tau.gradient_g));
    sipr::ResidualToken tok_tc =
        sipr::ResidualToken::make(r_tc, 0.5 * tok_tau.model_r, g_tc, sipr::MapIndex::TauC);

    sipr::RecoverablePond pond;
    pond.energy = scan->energy0;
    pond.energy_min = scan->energy_min;
    pond.withheld_loss = 0.0;

    const auto id_step = sipr::residual_step(tok_id, pond, scan->params, scan->seat_dt);
    const auto c_step = sipr::residual_step(tok_c, pond, scan->params, scan->seat_dt);
    const auto tau_step = sipr::residual_step(tok_tau, pond, scan->params, scan->seat_dt);
    const auto tc_step = sipr::residual_step(tok_tc, pond, scan->params, scan->seat_dt);
    (void)id_step;

    const double recon = std::min(std::min(tok_id.reconstructible_fraction(), tok_c.reconstructible_fraction()),
                                   std::min(tok_tau.reconstructible_fraction(), tok_tc.reconstructible_fraction()));
    const double cycle_left =
        scan->design_runs > 0.0 ? clamp01(1.0 - wafer.flights_flown / scan->design_runs) : 0.0;
    const double span = std::max(scan->energy0 - pond.energy_min, 1e-12);
    const double health = clamp01((std::min(pond.energy, scan->energy0) - pond.energy_min) / span);
    const bool on_wall = (wafer.width.recorded && wafer.width.wall) ||
                         (wafer.gap.recorded && wafer.gap.wall) ||
                         (wafer.thick.recorded && wafer.thick.wall);
    const int contractive =
        (id_step.second && c_step.second && tau_step.second && tc_step.second) ? 1 : 0;

    wafer.recon = recon;
    wafer.cycle_left = cycle_left;
    wafer.withheld = pond.withheld_loss;
    wafer.contractive = contractive;
    wafer.runs = scan->design_runs * cycle_left * health * recon;
    wafer.disposition = bucket_of(wafer.runs, wafer.off_spec, on_wall, contractive);

    const auto existing = std::find_if(scan->wafers.begin(), scan->wafers.end(), [&](const WaferResult& item) {
        return std::strcmp(item.id, wafer.id) == 0;
    });
    if (existing == scan->wafers.end()) {
        scan->wafers.push_back(wafer);
    } else {
        *existing = wafer;
    }
    return 0;
}

int sipr_ship_wafer_disposition(const SiprShipScan* scan, const char* wafer_id) {
    if (!scan || !wafer_id) {
        return -1;
    }
    for (const WaferResult& wafer : scan->wafers) {
        if (std::strcmp(wafer.id, wafer_id) == 0) {
            return wafer.disposition;
        }
    }
    return -1;
}

namespace {

void print_gage_line(FILE* out, const char* label, GageId id, const Equated& equated, const SiprGage& gage,
                     bool governing) {
    if (!equated.recorded) {
        std::fprintf(out, "    %-10s not recorded\n", label);
        return;
    }
    const char* mark = (governing && equated.abs_tol > 1e-9) ? "  governing" : "";
    const char* spec = equated.off ? "OFF SPEC" : (equated.wall ? "ON WALL" : "in spec");
    std::fprintf(out,
                 "    %-10s %8.3f    recorded %8.3f  +%.3f / -%.3f    residual %+6.2f tol  %-8s %s%s\n",
                 label, gage.current, gage.nominal, gage.tol_plus, gage.tol_minus, equated.signed_tol, spec,
                 side_word(id, equated.signed_tol), mark);
}

void print_position(FILE* out, const WaferResult& wafer) {
    std::fprintf(out, "    position   row %-3d bay %-3d   sta %6.2f m   clock %+6.1f° %s\n", wafer.row,
                 wafer.bay, wafer.station_m, wafer.clock_deg, hand_name(wafer.clock_deg));
}

const char* driver_of(const WaferResult& wafer) {
    const double gage_factor = wafer.recon;
    if (wafer.off_spec || (wafer.governing != kNone && gage_factor < wafer.cycle_left - 1e-9)) {
        return gage_name(wafer.governing);
    }
    if (wafer.cycle_left < gage_factor - 1e-9) {
        return "recorded flight count";
    }
    return "width residual and flight count";
}

void print_wafer(FILE* out, const WaferResult& wafer) {
    std::fprintf(out, "  %s\n", wafer.id);
    print_position(out, wafer);
    print_gage_line(out, "width", kWidth, wafer.width, wafer.width_gage, wafer.governing == kWidth);
    print_gage_line(out, "gap", kGap, wafer.gap, wafer.gap_gage, wafer.governing == kGap);
    print_gage_line(out, "thickness", kThick, wafer.thick, wafer.thick_gage, wafer.governing == kThick);
    std::fprintf(out, "    runs left  %5.1f    from %s\n", wafer.runs, driver_of(wafer));
}

bool walk_less(const WaferResult* a, const WaferResult* b) {
    if (a->station_m != b->station_m) {
        return a->station_m < b->station_m;
    }
    if (std::abs(a->clock_deg) != std::abs(b->clock_deg)) {
        return std::abs(a->clock_deg) < std::abs(b->clock_deg);
    }
    return std::strcmp(a->id, b->id) < 0;
}

}  // namespace

int sipr_ship_report_fprint(const SiprShipScan* scan, FILE* out) {
    if (!scan || !out) {
        return -1;
    }

    int counts[4] = {};
    int worst = SIPR_OPERATIONAL;
    int off_count = 0;
    for (const WaferResult& wafer : scan->wafers) {
        counts[wafer.disposition] += 1;
        if (worse_ship(wafer.disposition, worst)) {
            worst = wafer.disposition;
        }
        if (wafer.off_spec) {
            off_count += 1;
        }
    }

    std::fprintf(out, "SIPR WAFER MAINTENANCE REPORT\n");
    std::fprintf(out, "Constitutive scan. Recorded tolerances are host parameters, not flight limits.\n");
    std::fprintf(out, "Gage units are millimeters. Residual is current minus recorded nominal, divided by the recorded tolerance on that side.\n\n");
    std::fprintf(out, "Recorded parameters\n");
    std::fprintf(out, "  design runs     %.1f\n", scan->design_runs);
    std::fprintf(out, "  chi_k           %.3f\n", scan->params.chi_k);
    std::fprintf(out, "  c_bmo           %.3f\n", scan->params.c_bmo);
    std::fprintf(out, "  kappa           %.3f\n", scan->params.contraction_factor());
    std::fprintf(out, "  safety wall     %.3f\n", scan->params.safety_wall);
    std::fprintf(out, "  partner rebound %s\n", scan->params.partner_enabled ? "on" : "off");
    std::fprintf(out, "  seat dt         %.3f\n\n", scan->seat_dt);

    std::fprintf(out, "Wafers %zu    off spec %d    operational %d    10 runs %d    5 runs %d    replace %d\n",
                 scan->wafers.size(), off_count, counts[SIPR_OPERATIONAL], counts[SIPR_RUNS_10],
                 counts[SIPR_RUNS_5], counts[SIPR_REPLACE_NOW]);
    if (worst == SIPR_OPERATIONAL) {
        std::fprintf(out, "SHIP: OPERATIONAL — no maintenance from this scan\n\n");
    } else if (worst == SIPR_RUNS_10) {
        std::fprintf(out, "SHIP: SCHEDULE MAINTENANCE — WITHIN 10 RUNS\n\n");
    } else if (worst == SIPR_RUNS_5) {
        std::fprintf(out, "SHIP: SCHEDULE MAINTENANCE — WITHIN 5 RUNS\n\n");
    } else {
        std::fprintf(out, "SHIP: SCHEDULE MAINTENANCE — IMMEDIATE\n\n");
    }

    std::vector<const WaferResult*> off;
    for (const WaferResult& wafer : scan->wafers) {
        if (wafer.off_spec) {
            off.push_back(&wafer);
        }
    }
    std::sort(off.begin(), off.end(), walk_less);
    std::fprintf(out, "OFF SPEC WALK  (nose to aft, belly first)\n");
    if (off.empty()) {
        std::fprintf(out, "  none\n\n");
    } else {
        int step = 1;
        for (const WaferResult* wafer : off) {
            const Equated* governed = wafer->governing == kGap     ? &wafer->gap
                                       : wafer->governing == kThick ? &wafer->thick
                                                                     : &wafer->width;
            std::fprintf(out, "  %d. %-8s  row %-3d bay %-3d  sta %6.2f m  clock %+6.1f° %-9s  %s %s  residual %+5.2f tol\n",
                         step++, wafer->id, wafer->row, wafer->bay, wafer->station_m, wafer->clock_deg,
                         hand_name(wafer->clock_deg), gage_name(wafer->governing),
                         side_word(wafer->governing, governed->signed_tol), governed->signed_tol);
        }
        std::fprintf(out, "\n");
    }

    const int sections[4] = {SIPR_REPLACE_NOW, SIPR_RUNS_5, SIPR_RUNS_10, SIPR_OPERATIONAL};
    for (int section : sections) {
        std::fprintf(out, "%s\n", disposition_name(section));
        std::vector<const WaferResult*> group;
        for (const WaferResult& wafer : scan->wafers) {
            if (wafer.disposition == section) {
                group.push_back(&wafer);
            }
        }
        std::sort(group.begin(), group.end(), walk_less);
        if (group.empty()) {
            std::fprintf(out, "  none\n\n");
            continue;
        }
        for (const WaferResult* wafer : group) {
            print_wafer(out, *wafer);
        }
        std::fprintf(out, "\n");
    }
    return 0;
}

void sipr_ship_scan_destroy(SiprShipScan* scan) { delete scan; }
