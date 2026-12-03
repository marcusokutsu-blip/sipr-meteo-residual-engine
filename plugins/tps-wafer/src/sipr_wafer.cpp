#include "sipr_wafer.h"

#include "sipr_residual.hpp"

#include <cmath>

namespace {

bool finite_sample(const SiprTelemetry& s) {
    const double values[] = {s.t_measured_k,
                             s.t_model_k,
                             s.heat_flux_mw_m2,
                             s.heat_flux_model_mw_m2,
                             s.strain_micro,
                             s.strain_model_micro,
                             s.thickness_mm,
                             s.emissivity,
                             s.crack_index,
                             s.flights_flown};
    for (double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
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

}  // namespace

struct SiprWaferScan {
    sipr::ResidualParams params;
    sipr::RecoverablePond pond;
    sipr::ResidualToken tok_id;
    sipr::ResidualToken tok_c;
    sipr::ResidualToken tok_tau;
    sipr::ResidualToken tok_tauc;
    double t_wall_k = 1650.0;
    double q_wall = 4.0;
    double strain_wall = 2000.0;
    double thickness_nominal_mm = 30.0;
    double emissivity_nominal = 0.85;
    double t_scale_k = 200.0;
    double q_scale = 1.0;
    double strain_scale = 500.0;
    double design_flights = 100.0;
    double energy0 = 1.0;
    double replace_fraction = 0.20;
    double watch_fraction = 0.60;
    double crack_replace = 0.85;
    double seat_dt = 0.1;
    double g_peak = 0.0;
    double recon_worst = 1.0;
    double flights_flown = 0.0;
    double crack_peak = 0.0;
    int samples = 0;
    int contractive = 1;
};

void sipr_life_params_default(SiprLifeParams* params) {
    if (!params) {
        return;
    }
    params->chi_k = 0.25;
    params->c_bmo = 0.5;
    params->partner_enabled = 1;
    params->safety_wall = 1.0;
    params->t_wall_k = 1650.0;
    params->q_wall_mw_m2 = 4.0;
    params->strain_wall_micro = 2000.0;
    params->thickness_nominal_mm = 30.0;
    params->emissivity_nominal = 0.85;
    params->t_scale_k = 200.0;
    params->q_scale_mw_m2 = 1.0;
    params->strain_scale_micro = 500.0;
    params->design_flights = 100.0;
    params->energy0 = 1.0;
    params->energy_min = 0.15;
    params->replace_fraction = 0.20;
    params->watch_fraction = 0.60;
    params->crack_replace = 0.85;
    params->seat_dt = 0.1;
}

SiprWaferScan* sipr_wafer_scan_create(const SiprLifeParams* params) {
    SiprLifeParams fallback;
    if (!params) {
        sipr_life_params_default(&fallback);
        params = &fallback;
    }

    auto* scan = new SiprWaferScan();
    scan->params.chi_k = params->chi_k;
    scan->params.c_bmo = params->c_bmo;
    scan->params.partner_enabled = params->partner_enabled != 0;
    scan->params.safety_wall = params->safety_wall;
    scan->t_wall_k = params->t_wall_k;
    scan->q_wall = params->q_wall_mw_m2;
    scan->strain_wall = params->strain_wall_micro;
    scan->thickness_nominal_mm = std::max(params->thickness_nominal_mm, 1e-6);
    scan->emissivity_nominal = std::max(params->emissivity_nominal, 1e-6);
    scan->t_scale_k = std::max(params->t_scale_k, 1e-9);
    scan->q_scale = std::max(params->q_scale_mw_m2, 1e-9);
    scan->strain_scale = std::max(params->strain_scale_micro, 1e-9);
    scan->design_flights = std::max(params->design_flights, 0.0);
    scan->energy0 = params->energy0;
    scan->replace_fraction = clamp01(params->replace_fraction);
    scan->watch_fraction = clamp01(std::max(params->watch_fraction, scan->replace_fraction));
    scan->crack_replace = clamp01(params->crack_replace);
    scan->seat_dt = params->seat_dt;
    scan->pond.energy_min = params->energy_min;
    if (!(scan->energy0 > scan->pond.energy_min)) {
        scan->energy0 = scan->pond.energy_min + 1.0;
    }
    sipr_wafer_scan_reset(scan);
    return scan;
}

void sipr_wafer_scan_reset(SiprWaferScan* scan) {
    if (!scan) {
        return;
    }
    scan->pond.energy = scan->energy0;
    scan->pond.withheld_loss = 0.0;
    scan->tok_id = sipr::ResidualToken::make(0.0, 0.0, 0.0, sipr::MapIndex::Id);
    scan->tok_c = sipr::ResidualToken::make(0.0, 0.0, 0.0, sipr::MapIndex::C);
    scan->tok_tau = sipr::ResidualToken::make(0.0, 0.0, 0.0, sipr::MapIndex::Tau);
    scan->tok_tauc = sipr::ResidualToken::make(0.0, 0.0, 0.0, sipr::MapIndex::TauC);
    scan->g_peak = 0.0;
    scan->recon_worst = 1.0;
    scan->flights_flown = 0.0;
    scan->crack_peak = 0.0;
    scan->samples = 0;
    scan->contractive = 1;
}

int sipr_wafer_scan_push(SiprWaferScan* scan, const SiprTelemetry* sample) {
    if (!scan || !sample || !finite_sample(*sample)) {
        return -1;
    }

    const double thermal_over = std::max(0.0, sample->t_measured_k - sample->t_model_k);
    const double t_margin = std::max(scan->t_wall_k - sample->t_model_k, 1.0);
    double g_id = clamp01(thermal_over / t_margin);
    if (sample->t_measured_k >= scan->t_wall_k) {
        g_id = 1.0;
    }
    const double r_id = std::abs(sample->t_model_k - sample->t_measured_k) / scan->t_scale_k;
    const double h_id =
        std::abs(scan->emissivity_nominal - sample->emissivity) / scan->emissivity_nominal;

    const double q_over = std::max(0.0, sample->heat_flux_mw_m2 - sample->heat_flux_model_mw_m2);
    const double q_margin = std::max(scan->q_wall - sample->heat_flux_model_mw_m2, 1e-6);
    double g_c = clamp01(q_over / q_margin);
    if (sample->heat_flux_mw_m2 >= scan->q_wall) {
        g_c = 1.0;
    }
    const double r_c =
        std::abs(sample->heat_flux_model_mw_m2 - sample->heat_flux_mw_m2) / scan->q_scale;
    const double thick_loss =
        clamp01((scan->thickness_nominal_mm - sample->thickness_mm) / scan->thickness_nominal_mm);
    g_c = std::max(g_c, thick_loss);
    const double h_c = thick_loss;

    const double strain_excess = std::abs(sample->strain_micro - sample->strain_model_micro);
    const double strain_margin =
        std::max(scan->strain_wall - std::abs(sample->strain_model_micro), 1.0);
    double g_tau = clamp01(strain_excess / strain_margin);
    if (std::abs(sample->strain_micro) >= scan->strain_wall) {
        g_tau = 1.0;
    }
    const double crack = clamp01(sample->crack_index);
    g_tau = std::max(g_tau, crack);
    const double r_tau = strain_excess / scan->strain_scale;
    const double h_tau = crack;

    // TauC is the composition of the three classes. Not a fifth map.
    const double r_tc = 0.5 * (r_id + r_c);
    const double h_tc = 0.5 * (h_id + h_tau);
    const double g_tc = std::max(g_id, std::max(g_c, g_tau));

    scan->tok_id = sipr::ResidualToken::make(r_id, h_id, g_id, sipr::MapIndex::Id);
    scan->tok_c = sipr::ResidualToken::make(r_c, h_c, g_c, sipr::MapIndex::C);
    scan->tok_tau = sipr::ResidualToken::make(r_tau, h_tau, g_tau, sipr::MapIndex::Tau);
    scan->tok_tauc = sipr::ResidualToken::make(r_tc, h_tc, g_tc, sipr::MapIndex::TauC);

    const auto id_step = sipr::residual_step(scan->tok_id, scan->pond, scan->params, scan->seat_dt);
    const auto c_step = sipr::residual_step(scan->tok_c, scan->pond, scan->params, scan->seat_dt);
    const auto tau_step =
        sipr::residual_step(scan->tok_tau, scan->pond, scan->params, scan->seat_dt);
    const auto tc_step =
        sipr::residual_step(scan->tok_tauc, scan->pond, scan->params, scan->seat_dt);

    const double joint = std::min(std::min(scan->tok_id.reconstructible_fraction(),
                                            scan->tok_c.reconstructible_fraction()),
                                   std::min(scan->tok_tau.reconstructible_fraction(),
                                            scan->tok_tauc.reconstructible_fraction()));
    scan->recon_worst = std::min(scan->recon_worst, joint);
    scan->g_peak = std::max(scan->g_peak, g_tc);
    scan->crack_peak = std::max(scan->crack_peak, crack);
    scan->flights_flown = std::max(scan->flights_flown, std::max(sample->flights_flown, 0.0));
    if (!id_step.second || !c_step.second || !tau_step.second || !tc_step.second) {
        scan->contractive = 0;
    }
    scan->samples += 1;
    return 0;
}

int sipr_wafer_scan_report(const SiprWaferScan* scan, SiprLifeReport* report) {
    if (!scan || !report) {
        return -1;
    }

    const double cycle_left =
        scan->design_flights > 0.0
            ? clamp01(1.0 - scan->flights_flown / scan->design_flights)
            : 0.0;
    const double span = std::max(scan->energy0 - scan->pond.energy_min, 1e-12);
    const double booked = std::min(scan->pond.energy, scan->energy0);
    const double health_pond = clamp01((booked - scan->pond.energy_min) / span);
    const double recon = scan->samples == 0 ? 1.0 : scan->recon_worst;
    const double remaining = clamp01(cycle_left * health_pond * recon);

    int disposition = SIPR_KEEP;
    const bool floor = scan->samples > 0 && scan->pond.near_floor();
    if (floor || !scan->contractive || scan->crack_peak >= scan->crack_replace ||
        remaining < scan->replace_fraction) {
        disposition = SIPR_REPLACE;
    } else if (remaining < scan->watch_fraction) {
        disposition = SIPR_WATCH;
    }

    report->remaining_fraction = remaining;
    report->remaining_flights = scan->design_flights * remaining;
    report->reconstructible = recon;
    report->reconstructible_worst = scan->recon_worst;
    report->withheld_loss = scan->pond.withheld_loss;
    report->pond_energy = scan->pond.energy;
    report->gradient_g = scan->g_peak;
    report->cycle_fraction_left = cycle_left;
    report->contractive = scan->contractive;
    report->disposition = disposition;
    report->samples = scan->samples;
    report->recon_id = scan->tok_id.reconstructible_fraction();
    report->recon_c = scan->tok_c.reconstructible_fraction();
    report->recon_tau = scan->tok_tau.reconstructible_fraction();
    report->recon_tauc = scan->tok_tauc.reconstructible_fraction();
    report->r_id = scan->tok_id.model_r;
    report->h_id = scan->tok_id.obs_h;
    report->g_id = scan->tok_id.gradient_g;
    report->r_c = scan->tok_c.model_r;
    report->h_c = scan->tok_c.obs_h;
    report->g_c = scan->tok_c.gradient_g;
    report->r_tau = scan->tok_tau.model_r;
    report->h_tau = scan->tok_tau.obs_h;
    report->g_tau = scan->tok_tau.gradient_g;
    report->r_tauc = scan->tok_tauc.model_r;
    report->h_tauc = scan->tok_tauc.obs_h;
    report->g_tauc = scan->tok_tauc.gradient_g;
    return 0;
}

void sipr_wafer_scan_destroy(SiprWaferScan* scan) { delete scan; }
