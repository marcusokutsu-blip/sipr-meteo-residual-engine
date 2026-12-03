// C ABI — heat-shield maintenance scan.
// Equates the residual of current width (and any other recorded gage)
// against the recorded tolerance, then buckets work life.
// Positions are host grid coordinates. Tolerances are host records.
// Nothing in this header is a flight limit.

#ifndef SIPR_WAFER_H
#define SIPR_WAFER_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#define SIPR_API __declspec(dllexport)
#else
#define SIPR_API __attribute__((visibility("default")))
#endif

#define SIPR_OPERATIONAL 0
#define SIPR_RUNS_10 1
#define SIPR_RUNS_5 2
#define SIPR_REPLACE_NOW 3

typedef struct SiprShipScan SiprShipScan;

/* One recorded parameter: current measurement against a recorded nominal and tolerance. */
typedef struct SiprGage {
    int recorded;
    double current;
    double nominal;
    double tol_plus;
    double tol_minus;
} SiprGage;

/* One wafer at inspection. Width is required. Gap and thickness are recorded when the host has them. */
typedef struct SiprWaferSeat {
    char wafer_id[24];
    int row;
    int bay;
    double station_m;
    double clock_deg;
    double flights_flown;
    SiprGage width;
    SiprGage gap;
    SiprGage thickness;
} SiprWaferSeat;

typedef struct SiprLifeParams {
    double chi_k;
    double c_bmo;
    int partner_enabled;
    double safety_wall;
    double design_runs;
    double energy0;
    double energy_min;
    double seat_dt;
} SiprLifeParams;

SIPR_API void sipr_life_params_default(SiprLifeParams* params);

SIPR_API SiprShipScan* sipr_ship_scan_create(const SiprLifeParams* params);
SIPR_API void sipr_ship_scan_reset(SiprShipScan* scan);
SIPR_API int sipr_ship_scan_push(SiprShipScan* scan, const SiprWaferSeat* seat);
SIPR_API int sipr_ship_report_fprint(const SiprShipScan* scan, FILE* out);
SIPR_API void sipr_ship_scan_destroy(SiprShipScan* scan);

/* Disposition of one wafer after the scan. Returns -1 if the id was not pushed. */
SIPR_API int sipr_ship_wafer_disposition(const SiprShipScan* scan, const char* wafer_id);

#ifdef __cplusplus
}
#endif

#endif
