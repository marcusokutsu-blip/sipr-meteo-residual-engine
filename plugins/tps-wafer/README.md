# SIPR heat-shield wafer plugin

C++ maintenance scan. The host records two things, and the buckets are calculated from those only:

1. The manufacturer width degradation pattern. A series of `(runs, width)` points.
2. The thickness no-go spec. Nominal thickness, and the thickness at or below which the wafer is no-go.

Current width is placed on that pattern. That gives pattern runs left. Thickness then formulates the number:

```
margin     = (thickness − no-go) / (nominal − no-go)
runs left  = pattern runs left × margin
```

At or below the no-go, margin is 0 and the wafer is immediate, even if the width pattern still has life. Width past the last pattern point is also immediate.

Buckets:

- **Immediate replacement** — thickness no-go, width past the pattern, or formulated life gone
- **5 runs left**
- **10 runs left**
- **Operational** — more than 10 formulated runs

The ship takes the worst wafer. The off-spec walk lists only no-go thickness and width past the pattern, nose to aft, belly first, with row, bay, station, and clock.

The width departure from the pattern at the flights already flown is posted through the SIPR residual step. It does not replace the formulation above. Software only. Four maps, no fifth. Demo numbers are stand-ins, not a vehicle spec.

## Build

```sh
make -C plugins/tps-wafer test demo
```

## Call

```c
SiprShipScan* scan = sipr_ship_scan_create(NULL);
SiprPatternPoint pattern[] = {
    {0.0, 250.00}, {40.0, 249.80}, {80.0, 249.40}, {100.0, 249.20},
};
sipr_ship_scan_set_width_pattern(scan, pattern, 4);
sipr_ship_scan_set_thickness_nogo(scan, 30.0, 27.50);

SiprWaferSeat seat{};
/* id, row, bay, station_m, clock_deg, flights_flown, width_mm, thickness_mm */
sipr_ship_scan_push(scan, &seat);
sipr_ship_report_fprint(scan, stdout);
sipr_ship_scan_destroy(scan);
```

## Demo (stand-in pattern and no-go)

Pattern ends at 100 runs / 249.20 mm. Thickness no-go is 27.50 mm under a 30.00 mm nominal.

Ship result: **schedule maintenance — immediate**.

```
OFF SPEC WALK
  1. W-1603  row 19 bay 2  sta 24.20 m  clock +8.0° starboard   thickness NO-GO
  2. W-1844  row 22 bay 5  sta 28.80 m  clock +16.0° starboard  width PAST PATTERN

W-1603  width still on pattern (80 runs left) but thickness 27.40 mm is under no-go → 0
W-1844  width 249.05 mm is past 249.20 mm, thickness still above no-go → 0
W-1206  pattern says 5 runs, thickness margin 1.00 → 5
W-0707  pattern says 10 runs, thickness margin 0.50 → 5
W-0611  pattern says 10 runs, thickness at nominal → 10
W-0902  pattern says 20 runs, thickness margin 0.50 → 10
W-0102, W-0308, W-2101  operational
```

## Constitutive note

`docs/SIPR_SpaceX_heatshield_wafer.md`
