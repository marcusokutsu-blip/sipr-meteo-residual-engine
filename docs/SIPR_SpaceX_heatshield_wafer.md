WORKING NOTE — HEAT-SHIELD WAFER WORK LIFE

SIPR residual plug-in on host telemetry

3 December 2026

Author. Marcus Scott Okutsu · Independent researcher · Clovis, California

Folder. plugins/tps-wafer/

Parent. SIPR meteorological residual engine. Locked NASA / SpaceX meteorological note, 29 October 2026.

House rules. Given first. Constitutive second. Open named. No fifth face. Software paths only. No new instruments. No flight limits invented here.

1. Purpose

A C++ plug-in a host can link beside an existing thermal-protection analysis.
The host already owns the entry model, the telemetry, and the inspection.
The plug-in posts the residual of each wafer through the same residual step as the Rust crate and returns remaining work life.
It does not replace the aerothermal solver, the structural model, or a certification life limit.

Intended host class: a C++ process that can export per-wafer temperature, heat flux, strain, thickness, emissivity, crack index, and flights flown.
SpaceX-class entry and recovery is the application named in the parent note.
This tree does not ship SpaceX data and does not speak for SpaceX.

2. Given host objects

Per wafer, per seat:

- Model temperature, heat flux, and strain.
- Measured temperature, heat flux, and strain.
- Coating emissivity, remaining thickness, crack index from inspection.
- Flights already flown.
- Host walls the operator chooses to stand in for the material ceiling. The defaults in code (1650 K, 4 MW/m², 2000 microstrain, 30 mm, 100 flights) are constitutive stand-ins so the demo runs. They are not a published vehicle limit.

3. Constitutive map — telemetry to residual

Same token as the meteorological engine: (R, H, G, map).

- Id. Direct thermal mismatch. R is |T_model − T_meas| / T_scale. H is the emissivity residual. G is only the overrun past the model, toward the wall. A nominal pulse that the model already predicted does not spend G.
- C. Residual after the entry-physics step. R is the heat-flux leftover. H is thickness loss. G takes the worse of flux overrun and recession.
- Tau. Lagged mechanical partner. R is the strain leftover. H is the crack index. G takes the worse of strain headroom and the crack index.
- TauC. Composition of the three. Not a fifth constructor.

Map index travels with the key. All four maps remain involutions, as in the crate.
Dual inverse, snap cost, contraction factor, safety ceiling, and recoverable pond are unchanged.
`seat_dt` is the nondimensional seat, default 0.1. Mission elapsed time is not passed into the pond.

Partner enabled: recoverable content is posted back. Partner disabled: the same content is withheld. Withheld is the side-test for an inspection that must not credit the wafer.

4. Work life

The operative measure remains the joint reconstructible fraction, not RMSE and not peak temperature alone.

```
remaining fraction = cycle fraction left × pond health × worst reconstructible seat
remaining flights  = design flights × remaining fraction
```

Cycle fraction left is given by the host flight counter.
Pond health is the recoverable pond above `energy_min`, capped so rebound cannot mint flights past the life the wafer started with.
Worst seat is kept because a cooldown must not erase the seat that approached the wall.

Disposition: keep, watch, replace. Replace also fires on the crack-replace index, on leaving the safety ceiling, or on the pond floor.

5. Status

Plug-in skeleton and residual lock against the Rust step. Software only.
Real telemetry, real walls, and any credit for remaining life stay with the host program.
Analogies are not a qualification test.

Clovis, California

3 December 2026

M. S. O.
