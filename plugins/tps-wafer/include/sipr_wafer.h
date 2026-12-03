// C ABI for the SIPR heat-shield wafer plugin.
// Host flight software owns aerothermal truth. This library only posts residuals.
// Walls below are constitutive stand-ins, not flight limits.

#ifndef SIPR_WAFER_H
#define SIPR_WAFER_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#define SIPR_API __declspec(dllexport)
#else
#define SIPR_API __attribute__((visibility("default")))
#endif

#define SIPR_KEEP 0
#define SIPR_WATCH 1
#define SIPR_REPLACE 2

typedef struct SiprWaferScan SiprWaferScan;

typedef struct SiprTelemetry {
    double t_measured_k;
    double t_model_k;
    double heat_flux_mw_m2;
    double heat_flux_model_mw_m2;
    double strain_micro;
    double strain_model_micro;
    double thickness_mm;
    double emissivity;
    double crack_index;
    double flights_flown;
} SiprTelemetry;

typedef struct SiprLifeParams {
    double chi_k;
    double c_bmo;
    int partner_enabled;
    double safety_wall;
    double t_wall_k;
    double q_wall_mw_m2;
    double strain_wall_micro;
    double thickness_nominal_mm;
    double emissivity_nominal;
    double t_scale_k;
    double q_scale_mw_m2;
    double strain_scale_micro;
    double design_flights;
    double energy0;
    double energy_min;
    double replace_fraction;
    double watch_fraction;
    double crack_replace;
    double seat_dt;
} SiprLifeParams;

typedef struct SiprLifeReport {
    double remaining_fraction;
    double remaining_flights;
    double reconstructible;
    double reconstructible_worst;
    double withheld_loss;
    double pond_energy;
    double gradient_g;
    double cycle_fraction_left;
    int contractive;
    int disposition;
    int samples;
    double recon_id;
    double recon_c;
    double recon_tau;
    double recon_tauc;
    double r_id, h_id, g_id;
    double r_c, h_c, g_c;
    double r_tau, h_tau, g_tau;
    double r_tauc, h_tauc, g_tauc;
} SiprLifeReport;

SIPR_API void sipr_life_params_default(SiprLifeParams* params);

SIPR_API SiprWaferScan* sipr_wafer_scan_create(const SiprLifeParams* params);

SIPR_API void sipr_wafer_scan_reset(SiprWaferScan* scan);

SIPR_API int sipr_wafer_scan_push(SiprWaferScan* scan, const SiprTelemetry* sample);

SIPR_API int sipr_wafer_scan_report(const SiprWaferScan* scan, SiprLifeReport* report);

SIPR_API void sipr_wafer_scan_destroy(SiprWaferScan* scan);

#ifdef __cplusplus
}
#endif

#endif
