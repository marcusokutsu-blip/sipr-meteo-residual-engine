# Integration Guide — SIPR Meteorological Residual Engine

This guide shows how NASA, SpaceX, national weather services, and academic institutions can plug the residual engine into their current software.

## Design Boundary

The crate is a **post-processor**. It receives residual arrays from the host dynamical core and returns rebound / reconstructible residuals under contained thresholds. It does not advance the host time step, does not own the Navier–Stokes or atmospheric physics, and does not replace data-assimilation pipelines.

## Mapping Host Residuals to ResidualToken

| Host quantity                        | ResidualToken field | Typical map |
|--------------------------------------|---------------------|-------------|
| Model tendency leftover / forecast-minus-analysis | `model_r`          | Id or C    |
| Analysis-minus-observation innovation | `obs_h`            | Id or Tau  |
| Thermodynamic / shear / moisture / data-density gradient | `gradient_g` (0–1) | —          |
| Residual class                       | `map`              | Id, C, Tau, TauC |

Map index travels with the residual key. Dual inverse uses the Klein involution.

## Call Pattern

1. After a host physics or analysis step, extract residual fields on the grid.
2. For each cell (or reduced set), construct `ResidualToken::new(r, h, g, map)`.
3. Call `residual_step(&mut token, &mut pond, &params, dt)`.
4. Write the updated `model_r` / `obs_h` back as a corrective increment, gated by the host safety ceiling (CFL, energy conservation, instrument noise floor).
5. Book any withheld loss into the recoverable pond (E_SIPR analogue).

## Host-Specific Notes

### ClimaAtmos.jl (preferred)
- Use the existing data-assimilation and machine-learning interfaces.
- Post the residual step after a tendency evaluation or analysis increment.
- The model is GPU-native; the residual step is lightweight and can run on CPU or be called from Julia via future bindings.

### WRF / WRF-JAX / MPAS
- Treat as a post-processor on analysis-minus-observation innovations and model tendency leftovers.
- Atmospheric noise (fronts, rain fade) supplies the gradient residual G.

### Generic residual-array feed
Any host that can export residual arrays (NetCDF, GRIB, in-memory) can feed the library. A future C ABI or Python binding will simplify this.

### Heat-shield wafer host (C++)
`plugins/tps-wafer/` is the maintenance scan for one ship of wafers.
The host records a manufacturer width degradation pattern (`runs`, `width` points) and a thickness no-go (nominal, and the thickness at or below which the wafer is no-go).
Each wafer then supplies current width, current thickness, flights flown, and position.
Pattern runs left are read off the width pattern. Formulated runs are that life times the thickness margin above the no-go. At or below the no-go, the wafer is immediate.
Buckets: immediate replacement, 5 runs, 10 runs, operational.
The off-spec walk lists thickness no-go and width past the pattern, in station order.
Demo numbers are constitutive stand-ins. Build with `make -C plugins/tps-wafer test demo`. The residual lock test must stay aligned with `src/lib.rs`.

## Safety Ceiling

Set `ResidualParams.safety_wall` below the host’s calibrated wall. The `inside_safety` check and reconstructible-fraction metric keep the operating point inside published limits. Usual external skill scores are not the operative bound.

## Constitutive Status

This is a testing vehicle. Results are constitutive under the residual model. Real-link or operational noise floors cap the credit. Full NWP remains on the host.
