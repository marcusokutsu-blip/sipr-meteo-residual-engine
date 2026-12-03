//! SIPR Meteorological Residual Engine — constitutive post-processor skeleton
//!
//! Extracted only the useful residual-ledger mechanics from the seed:
//! partner/rebound vs withheld, snap cost, contraction factor, recoverable pond.
//! Full 10-DoF stepper, Raychaudhuri tube, and geometry shell are ignored.
//!
//! No fifth face. Software-only residual layer for host dynamical cores.

use std::f64;

/// Klein-group map index. Travels with the residual key. No fifth constructor.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum MapIndex {
    Id,
    C,
    Tau,
    TauC,
}

impl MapIndex {
    /// Involution: the inverse map under the Klein group.
    pub fn inverse(self) -> Self {
        match self {
            MapIndex::Id => MapIndex::Id,
            MapIndex::C => MapIndex::C,
            MapIndex::Tau => MapIndex::Tau,
            MapIndex::TauC => MapIndex::TauC,
        }
    }
}

/// Residual token: model residual R, observation residual H, gradient residual G.
/// Joint reconstructible fraction is the operative efficiency measure.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct ResidualToken {
    pub model_r: f64,
    pub obs_h: f64,
    pub gradient_g: f64,
    pub map: MapIndex,
}

impl ResidualToken {
    pub fn new(model_r: f64, obs_h: f64, gradient_g: f64, map: MapIndex) -> Self {
        Self {
            model_r,
            obs_h,
            gradient_g: gradient_g.clamp(0.0, 1.0),
            map,
        }
    }

    /// Dual inverse: recover one residual from the other plus G.
    /// When partner is enabled, posts the transfer; otherwise records withheld loss.
    pub fn dual_inverse(&self, partner_enabled: bool, snap_cost: f64) -> (ResidualToken, f64) {
        let transfer = 0.5 * self.model_r.abs() * (1.0 - 0.25 * snap_cost.min(0.99));
        let mut out = *self;

        if partner_enabled {
            // Post residual of each map against the inverse map of the partner.
            out.model_r = (self.model_r - transfer).max(0.0);
            out.obs_h += transfer * (1.0 - self.gradient_g);
            // Map travels; inverse posting uses the involution.
            out.map = self.map.inverse();
            (out, 0.0)
        } else {
            // Withheld restorative channel side-test.
            out.model_r = (self.model_r - transfer).max(0.0);
            (out, transfer)
        }
    }

    /// Joint reconstructible fraction under the current token.
    pub fn reconstructible_fraction(&self) -> f64 {
        let total = self.model_r.abs() + self.obs_h.abs();
        if total < 1e-12 {
            1.0
        } else {
            (1.0 - self.gradient_g).clamp(0.0, 1.0)
        }
    }
}

/// Contained thresholds and pavement parameters used by the residual gate.
/// Contraction factor and snap cost are retained from the useful seed mechanics.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct ResidualParams {
    /// Scale-compression parameter.
    pub chi_k: f64,
    /// BMO semi-norm bound used in contraction.
    pub c_bmo: f64,
    /// Whether partner/rebound posting is enabled.
    pub partner_enabled: bool,
    /// Host-supplied safety wall (CFL, energy, or instrument noise floor analogue).
    pub safety_wall: f64,
}

impl Default for ResidualParams {
    fn default() -> Self {
        Self {
            chi_k: 0.25,
            c_bmo: 0.5,
            partner_enabled: true,
            safety_wall: 1.0,
        }
    }
}

impl ResidualParams {
    /// Contraction factor κ = χ_k · C_bmo (strictly < 1 when inside contraction band).
    pub fn contraction_factor(&self) -> f64 {
        (self.chi_k * self.c_bmo).max(0.0)
    }

    pub fn is_contractive(&self) -> bool {
        self.contraction_factor() < 1.0
    }

    /// Snap cost analogue used by the residual gate.
    pub fn snap_cost(&self, width: f64) -> f64 {
        let kappa = self.contraction_factor();
        (kappa * width.max(1e-9)).min(0.99)
    }

    /// True when the token is inside the safety ceiling.
    pub fn inside_safety(&self, token: &ResidualToken) -> bool {
        token.gradient_g < self.safety_wall
    }
}

/// Recoverable exterior / pond scalar. Floor behaviour retained from the useful seed.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct RecoverablePond {
    pub energy: f64,
    pub energy_min: f64,
    pub withheld_loss: f64,
}

impl RecoverablePond {
    pub fn apply_transfer(&mut self, transfer: f64, partner_enabled: bool, dt: f64) {
        if partner_enabled {
            self.energy = (self.energy + transfer * dt).max(0.0);
        } else {
            self.withheld_loss += transfer;
            self.energy = (self.energy - transfer * dt).max(0.0);
        }
    }

    pub fn near_floor(&self) -> bool {
        (self.energy - self.energy_min).abs() <= 1e-6
    }
}

/// One residual step: dual inverse + threshold gate + pond update.
/// Returns the updated token, withheld loss (if any), and whether the step was contractive.
pub fn residual_step(
    token: &mut ResidualToken,
    pond: &mut RecoverablePond,
    params: &ResidualParams,
    dt: f64,
) -> (f64, bool) {
    let h = dt.max(0.0);
    let snap = params.snap_cost(token.gradient_g + 0.1);
    let (updated, withheld) = token.dual_inverse(params.partner_enabled, snap);
    *token = updated;

    pond.apply_transfer(token.model_r.abs() * 0.1, params.partner_enabled, h);

    let contractive = params.is_contractive() && params.inside_safety(token);
    (withheld, contractive)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn partner_enabled_posts_rebound_and_withheld_records_loss() {
        let mut token_on = ResidualToken::new(2.0, 0.0, 0.2, MapIndex::Id);
        let mut pond_on = RecoverablePond {
            energy: 5.0,
            energy_min: 1.0,
            withheld_loss: 0.0,
        };
        let params_on = ResidualParams::default();
        let (withheld_on, _) = residual_step(&mut token_on, &mut pond_on, &params_on, 0.1);
        assert_eq!(withheld_on, 0.0);
        assert!(token_on.obs_h > 0.0);

        let mut token_off = ResidualToken::new(2.0, 0.0, 0.2, MapIndex::Id);
        let mut pond_off = RecoverablePond {
            energy: 5.0,
            energy_min: 1.0,
            withheld_loss: 0.0,
        };
        let mut params_off = ResidualParams::default();
        params_off.partner_enabled = false;
        let (withheld_off, _) = residual_step(&mut token_off, &mut pond_off, &params_off, 0.1);
        assert!(withheld_off > 0.0);
        assert!(pond_off.withheld_loss > 0.0);
    }

    #[test]
    fn four_maps_are_closed_under_inverse() {
        assert_eq!(MapIndex::Id.inverse(), MapIndex::Id);
        assert_eq!(MapIndex::C.inverse(), MapIndex::C);
        assert_eq!(MapIndex::Tau.inverse(), MapIndex::Tau);
        assert_eq!(MapIndex::TauC.inverse(), MapIndex::TauC);
    }
}
