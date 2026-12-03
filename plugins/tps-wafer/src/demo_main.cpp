// Inspection scan against recorded width, gap, and thickness tolerances.
// Stations and tolerances are stand-ins so the report can be read without a host core.

#include "sipr_wafer.h"

#include <cstdio>
#include <cstring>

namespace {

SiprGage gage(double current, double nominal, double tol_plus, double tol_minus) {
    SiprGage out{};
    out.recorded = 1;
    out.current = current;
    out.nominal = nominal;
    out.tol_plus = tol_plus;
    out.tol_minus = tol_minus;
    return out;
}

SiprGage nominal_width() { return gage(250.0, 250.0, 0.20, 0.20); }
SiprGage nominal_gap() { return gage(0.50, 0.50, 0.05, 0.05); }
SiprGage nominal_thick() { return gage(30.0, 30.0, 0.40, 0.40); }

void set_id(SiprWaferSeat* seat, const char* id) {
    std::snprintf(seat->wafer_id, sizeof(seat->wafer_id), "%s", id);
}

int expect(const SiprShipScan* scan, const char* id, int want) {
    const int got = sipr_ship_wafer_disposition(scan, id);
    if (got != want) {
        std::fprintf(stderr, "bucket mismatch %s got %d want %d\n", id, got, want);
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    SiprLifeParams params;
    sipr_life_params_default(&params);
    SiprShipScan* scan = sipr_ship_scan_create(&params);

    SiprWaferSeat seat{};

    set_id(&seat, "W-0102");
    seat.row = 1;
    seat.bay = 1;
    seat.station_m = 2.40;
    seat.clock_deg = 0.0;
    seat.flights_flown = 4;
    seat.width = nominal_width();
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    set_id(&seat, "W-0308");
    seat.row = 4;
    seat.bay = 2;
    seat.station_m = 6.10;
    seat.clock_deg = -12.0;
    seat.flights_flown = 11;
    seat.width = gage(249.96, 250.0, 0.20, 0.20);
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    set_id(&seat, "W-2101");
    seat.row = 26;
    seat.bay = 1;
    seat.station_m = 33.00;
    seat.clock_deg = 2.0;
    seat.flights_flown = 6;
    seat.width = gage(250.02, 250.0, 0.20, 0.20);
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    // +0.90 tolerance on width → 10 runs, still inside the recorded band.
    set_id(&seat, "W-0611");
    seat.row = 8;
    seat.bay = 3;
    seat.station_m = 11.20;
    seat.clock_deg = 24.0;
    seat.flights_flown = 0;
    seat.width = gage(250.18, 250.0, 0.20, 0.20);
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    // Gap open by 0.90 tolerance. Width itself is in the middle of the band.
    set_id(&seat, "W-0902");
    seat.row = 11;
    seat.bay = 1;
    seat.station_m = 15.00;
    seat.clock_deg = 4.0;
    seat.flights_flown = 0;
    seat.width = nominal_width();
    seat.gap = gage(0.545, 0.50, 0.05, 0.05);
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    // In spec on every gage. Flight counter alone leaves 10 runs.
    set_id(&seat, "W-0707");
    seat.row = 9;
    seat.bay = 4;
    seat.station_m = 12.80;
    seat.clock_deg = -6.0;
    seat.flights_flown = 90;
    seat.width = nominal_width();
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    // Narrow by 0.95 tolerance → 5 runs.
    set_id(&seat, "W-1206");
    seat.row = 15;
    seat.bay = 6;
    seat.station_m = 19.50;
    seat.clock_deg = -30.0;
    seat.flights_flown = 0;
    seat.width = gage(249.81, 250.0, 0.20, 0.20);
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    // Thickness under the recorded minus tolerance.
    set_id(&seat, "W-1603");
    seat.row = 19;
    seat.bay = 2;
    seat.station_m = 24.20;
    seat.clock_deg = 8.0;
    seat.flights_flown = 20;
    seat.width = nominal_width();
    seat.gap = nominal_gap();
    seat.thickness = gage(29.20, 30.0, 0.40, 0.40);
    sipr_ship_scan_push(scan, &seat);

    // Width over the recorded plus tolerance.
    set_id(&seat, "W-1844");
    seat.row = 22;
    seat.bay = 5;
    seat.station_m = 28.80;
    seat.clock_deg = 16.0;
    seat.flights_flown = 17;
    seat.width = gage(250.36, 250.0, 0.20, 0.20);
    seat.gap = nominal_gap();
    seat.thickness = nominal_thick();
    sipr_ship_scan_push(scan, &seat);

    const int rc = sipr_ship_report_fprint(scan, stdout);

    int fails = 0;
    fails += expect(scan, "W-0102", SIPR_OPERATIONAL);
    fails += expect(scan, "W-0308", SIPR_OPERATIONAL);
    fails += expect(scan, "W-2101", SIPR_OPERATIONAL);
    fails += expect(scan, "W-0611", SIPR_RUNS_10);
    fails += expect(scan, "W-0902", SIPR_RUNS_10);
    fails += expect(scan, "W-0707", SIPR_RUNS_10);
    fails += expect(scan, "W-1206", SIPR_RUNS_5);
    fails += expect(scan, "W-1603", SIPR_REPLACE_NOW);
    fails += expect(scan, "W-1844", SIPR_REPLACE_NOW);
    sipr_ship_scan_destroy(scan);
    if (rc != 0 || fails != 0) {
        return 1;
    }
    return 0;
}
