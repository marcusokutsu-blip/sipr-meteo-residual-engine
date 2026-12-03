# SIPR heat-shield wafer plugin

C++ plug-in for a maintenance scan. The host sends each wafer's recorded width (and, when it has them, gap and thickness) plus where that wafer sits on the ship. The scan equates the residual of the current measurement against the recorded tolerance, runs it through the SIPR residual step, and prints remaining work life.

Buckets:

- **Immediate replacement** — outside the recorded tolerance, on the tolerance wall, or no runs left
- **5 runs left**
- **10 runs left**
- **Operational** — more than 10 runs

If any wafer is not operational, the ship line says to schedule maintenance, and the window is the worst wafer. Off-spec wafers are listed again in walk order: nose to aft, belly first, with row, bay, station, and clock.

Software only. Four Klein maps. No fifth face. Tolerances in the demo are stand-ins, not a vehicle spec and not SpaceX numbers.

## Build

```sh
make -C plugins/tps-wafer test demo
```

`test` locks the residual step to the Rust crate. `demo` prints a full maintenance report and checks the four buckets.

## What is equated

```
residual = (current − recorded nominal) / recorded tolerance on that side
```

Plus tolerance if the part is over nominal, minus tolerance if it is under. One tolerance unit is the wall. Width is posted on map Id, gap on C, thickness on Tau. TauC is the composition. The worst of those is the governing residual.

```
runs left = recorded design runs
            × fraction of design runs not yet flown
            × pond health
            × reconstructible fraction of the governing residual
```

A wafer inside tolerance can still fall into the 5-run or 10-run bucket when the residual has used the band, or when the recorded flight count has.

## Call

```c
SiprLifeParams params;
sipr_life_params_default(&params);
SiprShipScan* scan = sipr_ship_scan_create(&params);

SiprWaferSeat seat{};
/* seat.wafer_id, row, bay, station_m, clock_deg, flights_flown */
/* seat.width / gap / thickness: current, nominal, tol_plus, tol_minus */
sipr_ship_scan_push(scan, &seat);

sipr_ship_report_fprint(scan, stdout);
sipr_ship_scan_destroy(scan);
```

## Demo report (stand-in tolerances)

Ship result: **schedule maintenance — immediate**. Two wafers are off spec.

```
OFF SPEC WALK  (nose to aft, belly first)
  1. W-1603  row 19 bay 2  sta 24.20 m  clock +8.0° starboard  thickness thin  residual -2.00 tol
  2. W-1844  row 22 bay 5  sta 28.80 m  clock +16.0° starboard  width wide     residual +1.80 tol

IMMEDIATE REPLACEMENT   W-1603 (thickness)   W-1844 (width)
5 RUNS LEFT             W-1206  width residual -0.95 tol, still inside the band
10 RUNS LEFT            W-0611  width +0.90 tol
                        W-0902  gap open +0.90 tol
                        W-0707  in spec; 90 of 100 recorded runs already flown
OPERATIONAL             W-0102, W-0308, W-2101
```

## Constitutive note

`docs/SIPR_SpaceX_heatshield_wafer.md`
