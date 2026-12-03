# How SIPR / Quadratic Relativity Is Used for This Meteorological Application

## Constitutive Application

The SIPR Meteorological Residual Engine is an instance of the SIPR Residual Machine applied to numerical weather prediction and meteorological tracking.

SIPR (Scale-Invariant Phase Rebound) is the mechanism of Quadratic Relativity. The residual engine uses only the residual-ledger surface:

1. Dual residual ledgers  
   Model residual \( R \) (tendency leftover or forecast-minus-analysis) and observation residual \( H \) (analysis-minus-observation innovation) are bonded through the gradient residual \( G \) (thermodynamic, shear, moisture, or data-density gradient).

2. Four Klein maps  
   \(\{id, C, \tau, \tau C\}\) assigned to residual classes. Map index travels with the residual key. No fifth face.

3. Dual inverse  
   Each residual is posted against the inverse map of its partner. Recoverable content is rebounded; unrecoverable content is booked as withheld loss or into \( E_{\mathrm{SIPR}} \).

4. Contained thresholds  
   Snap cost \( \kappa \), contraction factor, and safety ceiling are computed against host capacities (CFL, conservation, instrument noise floor). External skill scores (RMSE, anomaly correlation) are not the operative bound. Joint reconstructible fraction is.

5. Scale identity and zoom  
   The same residual operation is used at every scale. Zoom-out projects what-if residuals at coarser scales (booking \( \kappa \) cost); zoom-in recovers via dual inverse against the fine floor. Useful for multi-scale weather (synoptic → mesoscale → convective).

6. Residual-of-residual hierarchy  
   Coherent seats (atmospheric fronts, data-density gradients) supply a Fourier-style membrane. Acceptance is gated by the floor \( \Theta(\kappa) \).

## Parent Documents

- Locked working note (29 October 2026): `SIPR_NASA_SpaceX_meteo_engine.md` (included in this repository under `docs/`).
- Roadmap and seed extraction notes (November 2026) in the parent SIPR program.
- Residual Machine formulation (December 2026) supplies the domain template used here.

The full SIPR / Quadratic Relativity volumes (Vol. 2 Navier–Stokes pavement, Vol. 4 Unifying Theory, and subsequent constitutive cables) remain the source of the mathematics. This crate is the open-source residual post-processor surface intended for community testing and host integration by NASA, SpaceX, weather services, and institutions of learning.

## House Rules Held

Given first. Constitutive second. Open named. No fifth face. Software only. Full operational dynamical core remains on the host.
