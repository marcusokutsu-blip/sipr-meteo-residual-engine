// Synthetic entry scan. Three windward wafers, twelve telemetry seats each.
// Numbers are constitutive stand-ins so the plugin can be exercised without
// a host core. Not a flight case.

#include "sipr_wafer.h"

#include <cmath>
#include <cstdio>

namespace {

const char* disposition_name(int disposition) {
    if (disposition == SIPR_REPLACE) {
        return "replace";
    }
    if (disposition == SIPR_WATCH) {
        return "watch";
    }
    return "keep";
}

struct WaferCase {
    const char* name;
    const char* note;
    int partner_enabled;
    double flights_flown;
    double crack;
    double emissivity;
    double thickness_mm;
    double t_bias_k;
    double t_amp_k;
    double q_bias;
    double strain_bias;
};

void run_case(const WaferCase& wafer) {
    SiprLifeParams params;
    sipr_life_params_default(&params);
    params.partner_enabled = wafer.partner_enabled;

    SiprWaferScan* scan = sipr_wafer_scan_create(&params);
    constexpr int kSeats = 12;
    for (int i = 0; i < kSeats; ++i) {
        const double phase = static_cast<double>(i) / static_cast<double>(kSeats - 1);
        const double pulse = std::sin(3.141592653589793 * phase);
        const double t_model = 300.0 + 1200.0 * pulse;
        const double q_model = 0.15 + 2.4 * pulse;
        const double strain_model = 80.0 + 420.0 * pulse;
        SiprTelemetry sample{};
        sample.t_model_k = t_model;
        sample.t_measured_k = t_model + wafer.t_bias_k + wafer.t_amp_k * pulse;
        sample.heat_flux_model_mw_m2 = q_model;
        sample.heat_flux_mw_m2 = q_model + wafer.q_bias * pulse;
        sample.strain_model_micro = strain_model;
        sample.strain_micro = strain_model + wafer.strain_bias * pulse;
        sample.thickness_mm = wafer.thickness_mm;
        sample.emissivity = wafer.emissivity;
        sample.crack_index = wafer.crack;
        sample.flights_flown = wafer.flights_flown;
        if (sipr_wafer_scan_push(scan, &sample) != 0) {
            std::fprintf(stderr, "%s rejected a sample\n", wafer.name);
        }
    }

    SiprLifeReport report{};
    sipr_wafer_scan_report(scan, &report);
    std::printf("%-8s  %-7s  %6.1f flights left  (%4.1f%%)  recon %.3f  G %.3f  withheld %.3f\n",
                wafer.name, disposition_name(report.disposition), report.remaining_flights,
                report.remaining_fraction * 100.0, report.reconstructible, report.gradient_g,
                report.withheld_loss);
    std::printf("          %s\n", wafer.note);
    std::printf("          last seat  Id %.3f   C %.3f   Tau %.3f   TauC %.3f\n\n", report.recon_id,
                report.recon_c, report.recon_tau, report.recon_tauc);
    sipr_wafer_scan_destroy(scan);
}

}  // namespace

int main() {
    std::puts("SIPR heat-shield wafer scan  —  constitutive demo, not a flight limit\n");
    std::puts("Design life 100 flights. Walls are stand-ins (1650 K, 4 MW/m^2, 2000 microstrain).\n");

    const WaferCase cases[] = {
        {"W-0142", "Nominal windward. Telemetry tracks the model. Partner rebound on.", 1, 12.0,
         0.0, 0.85, 30.0, 0.4, 0.0, 0.0, 0.0},
        {"W-0881", "Coating loss and a modest heat overrun. Still accountable. Partner on.", 1,
         28.0, 0.12, 0.62, 28.5, 15.0, 40.0, 0.25, 80.0},
        {"W-2204", "Crack, recession, strain leftover. Partner off, so the loss is withheld.", 0,
         46.0, 0.92, 0.70, 24.0, 30.0, 70.0, 0.8, 1500.0},
    };

    for (const WaferCase& wafer : cases) {
        run_case(wafer);
    }
    return 0;
}
