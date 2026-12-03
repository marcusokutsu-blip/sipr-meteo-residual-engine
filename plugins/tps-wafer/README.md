# SIPR heat-shield wafer plugin

C++ plug-in for a host that already has the aerothermal model and the telemetry.
It does not fly the vehicle and it does not replace the heat-shield analysis.
It posts each wafer's residuals through the same SIPR residual step as
`sipr_meteo_residual`, then reports how much work life is left.

Software only. Four Klein maps. No fifth face.
Walls in this tree are constitutive stand-ins, not flight limits, and not SpaceX numbers.

## Build

`g++` with C++17 is enough. CMake is not required.

```sh
make -C plugins/tps-wafer test demo
```

`test` locks the C++ residual step to the Rust crate (partner rebound, withheld loss, four involutions).
`demo` scans three synthetic wafers through a twelve-seat entry pulse.

## What the host sends

One `SiprTelemetry` seat per wafer:

| Host channel | Residual use | Map |
|---|---|---|
| Measured temperature vs model | Direct mismatch `R`, excess over the model toward the wall `G` | Id |
| Coating emissivity vs nominal | Observation residual `H` | Id |
| Heat flux vs model | Residual after the entry-physics step | C |
| Thickness vs nominal | Recession observation, and a wall approach | C |
| Strain vs model | Lagged mechanical residual | Tau |
| Crack index, 0 to 1 | Lagged observation, and a wall approach | Tau |
| Flights already flown | Work-life counter. Not a residual. | — |

`TauC` is the composition of those three. It is not a new constructor.

`partner_enabled = 1` posts recoverable margin back through the dual inverse (coating and overrun that the ledger can still account for).
`partner_enabled = 0` books that same residual as withheld loss. Use it when the inspection should not give the wafer credit.

The step interval is `seat_dt` (default 0.1), the same nondimensional seat the meteorological crate uses.
Do not pass raw mission seconds. A long `dt` would inflate the pond.

## Work life

Design life defaults to 100 flights. That number is a stand-in parameter.

```
remaining fraction = (flights left / design flights)
                     × pond health
                     × worst reconstructible fraction in the scan
```

- Pond health is the recoverable-pond energy, capped at the life it started with, above the scrap floor (`energy_min`, default 0.15).
- Reconstructible fraction is the crate's own measure: `1 − G` while a residual is present. The scan keeps the worst seat, so a peak that later cools is not forgotten.
- `keep` at or above 60%, `watch` down to 20%, `replace` below that, or on a crack at the replace index (default 0.85), or if the step leaves the safety ceiling.

External scores (RMSE, a single peak temperature) are not the bound.

## Call

```c
SiprLifeParams params;
sipr_life_params_default(&params);
SiprWaferScan* scan = sipr_wafer_scan_create(&params);

SiprTelemetry seat = { /* host channels */ };
sipr_wafer_scan_push(scan, &seat);

SiprLifeReport report;
sipr_wafer_scan_report(scan, &report);
/* report.remaining_flights, report.disposition (SIPR_KEEP / WATCH / REPLACE) */

sipr_wafer_scan_destroy(scan);
```

The shared library is `build/libsipr_tps_wafer.so`. The header is `include/sipr_wafer.h`.

## Demo, as run

```
W-0142    keep       87.8 flights left  (87.8%)  recon 0.998  G 0.002  withheld 0.000
W-0881    watch      47.8 flights left  (47.8%)  recon 0.663  G 0.337  withheld 0.000
W-2204    replace     0.6 flights left  ( 0.6%)  recon 0.013  G 0.987  withheld 1.827
```

`W-0142` tracks the model on flight 12.
`W-0881` has lost coating and is running hot; the residual is still accountable, so it is watched, not scrapped.
`W-2204` is cracked, recessed, and strained, with the partner channel closed. The withheld ledger is open and the wafer is at end of life.

## Constitutive note

`docs/SIPR_SpaceX_heatshield_wafer.md`
