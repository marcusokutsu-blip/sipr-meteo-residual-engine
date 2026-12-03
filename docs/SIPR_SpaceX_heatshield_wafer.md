WORKING NOTE — HEAT-SHIELD WAFER WORK LIFE

SIPR residual of current width against recorded tolerance

3 December 2026

Author. Marcus Scott Okutsu · Independent researcher · Clovis, California

Folder. plugins/tps-wafer/

Parent. SIPR meteorological residual engine. Locked NASA / SpaceX meteorological note, 29 October 2026.

House rules. Given first. Constitutive second. Open named. No fifth face. Software paths only. Recorded tolerances stay host parameters. No flight limits invented here.

1. Purpose

A C++ maintenance scan a host can link beside an existing inspection record.
The host already owns the wafer, the recorded nominal, the recorded tolerance, and the position on the ship.
The plug-in equates the residual of the current width (gap and thickness when recorded), posts that residual through the same residual step as the Rust crate, and prints work life in four buckets: immediate replacement, 5 runs left, 10 runs left, operational.
If any wafer is short of operational, the ship is marked for maintenance on the worst window.
Off-spec wafers are repeated in walk order so the crew can find them: station down the ship, then clock out from the belly.

This tree does not ship SpaceX data and does not speak for SpaceX.

2. Given host objects

Per wafer:

- Identity, row, bay, axial station, clock from the windward centerline.
- Recorded width: current, nominal, plus tolerance, minus tolerance.
- Recorded gap and thickness on the same four numbers, when the host has them.
- Flights already flown.
- Recorded design runs (default stand-in 100).

The demo nominals (width 250 mm ± 0.20, gap 0.50 mm ± 0.05, thickness 30 mm ± 0.40) are so the report can be read. They are not a vehicle specification.

3. Constitutive map

Residual of a recorded gage, in tolerance units:

```
residual = (current − nominal) / tolerance on that side
```

Sign is kept for the report (wide / narrow, open / closed, thick / thin). The token takes the absolute residual.

- Id. Width.
- C. Gap.
- Tau. Thickness.
- TauC. Composition of the three. Not a fifth constructor.

Gradient G is the absolute residual, clamped at the tolerance wall. On or outside the wall, G is 1 and the wafer is immediate.
Dual inverse, snap cost, contraction, safety ceiling, and the recoverable pond are the crate's step, unchanged.
`seat_dt` stays the nondimensional seat, default 0.1.

4. Work life and the ship

```
runs left = design runs × runs not yet flown × pond health × reconstructible fraction
```

The reconstructible fraction is the crate's own measure on the governing gage.
Buckets: immediate at the wall or below, then 5 runs, then 10 runs, then operational above 10.
The ship takes the worst bucket. The off-spec walk lists only wafers outside the recorded tolerance, in maintenance order, with row, bay, station, and clock.

5. Status

Plug-in prints the maintenance report. Residual step remains locked to `src/lib.rs`.
Real records, real tolerances, and any decision to pull a ship stay with the host program.

Clovis, California

3 December 2026

M. S. O.
