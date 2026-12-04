# SIPR Meteorological Residual Engine

Open-source Rust crate implementing the **Scale-Invariant Phase Rebound (SIPR)** residual-ledger layer for meteorological modeling and weather tracking.

This is a **constitutive residual post-processor**. It does **not** replace any host dynamical core (Navier–Stokes, atmospheric physics, or numerical weather prediction pavement). It sits on top of existing open-source or operational cores and supplies dual residual ledgers, four-map Klein assignment, dual inverse posting, and contained thresholds.

**Primary intended hosts**: ClimaAtmos.jl (preferred), WRF / WRF-JAX, MPAS, or any core that can export residual arrays.

**Status**: Constitutive testing vehicle. Not a host close. Software only. No fifth face.

Author: Marcus Scott Okutsu · Independent researcher · Fresno, California  
Theory: Quadratic Relativity (SIPR is the mechanism)

## Quick Start

```toml
[dependencies]
sipr_meteo_residual = { git = "https://github.com/marcusokutsu-blip/sipr-meteo-residual-engine" }
```

```rust
use sipr_meteo_residual::{ResidualToken, MapIndex, ResidualParams, residual_step, RecoverablePond};

let mut token = ResidualToken::new(1.2, 0.3, 0.15, MapIndex::Id);
let mut pond = RecoverablePond { energy: 5.0, energy_min: 1.0, withheld_loss: 0.0 };
let params = ResidualParams::default();

let (withheld, contractive) = residual_step(&mut token, &mut pond, &params, 0.1);
println!("Reconstructible: {:.3}", token.reconstructible_fraction());
```

## What This Crate Does

- **ResidualToken** `(model_r, obs_h, gradient_g, map)` — model residual R, observation residual H, gradient residual G, Klein map index.
- **Four maps** `{Id, C, Tau, TauC}` — Klein group. Map travels with the residual key. No fifth constructor.
- **Dual inverse** — recovers one residual from the other plus G. Partner-enabled posts the rebound; withheld records unaccounted loss (side-test).
- **Contained thresholds** — snap cost κ, contraction factor, safety ceiling relative to host walls (CFL, conservation, instrument noise floor).
- **Recoverable pond** — books leftover into E_SIPR when the partner channel is closed or the floor is not met.

Joint reconstructible fraction (under internal thresholds) is the operative efficiency measure. Usual external skill scores (RMSE, anomaly correlation) are not the bound.

## Integration for NASA, SpaceX, Weather Services, and Institutions

### ClimaAtmos.jl (preferred)
After a tendency evaluation or analysis increment, map the host residual fields onto `ResidualToken`s and call `residual_step`. The rebound residual can be written back as a corrective increment under the host’s safety ceiling.

### WRF / WRF-JAX / MPAS
Post-processor that reads analysis-minus-observation innovations and model tendency leftovers, applies the four maps and dual inverse, and writes rebound increments. Atmospheric noise (fronts, rain fade, etc.) drives G.

### Generic
Any host that can export residual arrays on a grid can feed the library (or a future C ABI / Python binding). The crate does not own the time step or the dynamical equations.

### Heat-shield wafers (C++ plug-in)
`plugins/tps-wafer/` places each wafer's current width on the manufacturer degradation pattern, then formulates remaining runs against the thickness no-go. The report buckets are immediate replacement, 5 runs, 10 runs, or operational. Off-spec wafers (thickness no-go, or width past the pattern) are listed with row, bay, station, and clock. Demo pattern and no-go are stand-ins, not flight limits. See `plugins/tps-wafer/README.md` and `docs/SIPR_SpaceX_heatshield_wafer.md`.

```sh
make -C plugins/tps-wafer test demo
```

See `docs/Integration_Guide.md` for the detailed plug-in outline.

## How SIPR / Quadratic Relativity Is Used for This App

This residual engine is a direct application of the SIPR Residual Machine (constitutive formulation, December 2026).

- Dual residual ledgers (model R, observation H) bonded by gradient residual G.
- Klein group four maps assigned to residual classes (direct mismatch, residual-after-physics, time-reversal/delayed, composition).
- Dual inverse posting and snap-cost thresholds.
- Contained internal quantities (κ, E_SIPR leftover) instead of external skill scores.
- Safety ceiling below host physical/numerical walls.
- Scale identity and zoom sequence for multi-scale weather (synoptic to convective).
- Residual-of-residual hierarchy with Fourier membrane for coherent seats (fronts, data-density gradients).

Parent working note: `docs/SIPR_NASA_SpaceX_meteo_engine.md` (locked 29 October 2026).  
Full constitutive cables live in the SIPR program volumes (Quadratic Relativity / SIPR). This crate exposes only the residual post-processor surface for community testing and host integration.

## House Rules

- Given first. Constitutive second. Open named.
- No fifth face.
- Software paths only.
- Full operational numerical weather prediction remains on the host core.
- Analogies are not Karp reductions. Clay / prize claims remain for peer review.

## License

MIT OR Apache-2.0

## Contributing

Community testing on real residual streams (synthetic or from open hosts) is invited. Full NWP replacement is out of scope. Pull requests that preserve the residual-post-processor boundary and the no-fifth-face rule are welcome.

See `CONTRIBUTING.md`.

## Contact / Program

SIPR program · Quadratic Relativity  
Author: Marcus Scott Okutsu · Fresno, California
