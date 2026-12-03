# Contributing

Thank you for considering a contribution to the SIPR Meteorological Residual Engine.

## Scope

This crate is a constitutive residual post-processor. Contributions should preserve:

- The residual-post-processor boundary (no replacement of host dynamical cores).
- The no-fifth-face rule.
- Dual residual ledgers, four Klein maps, dual inverse, and contained thresholds.
- Software-only paths.

Full NWP pavement replacement is out of scope.

## Process

1. Open an issue describing the proposed change.
2. Fork and create a branch.
3. Keep the public API focused on `ResidualToken`, four maps, dual inverse, and residual step.
4. Add or update tests.
5. Open a pull request.

Community testing on synthetic or open-host residual streams is especially welcome.

## License

By contributing you agree that your contributions will be licensed under the same MIT OR Apache-2.0 terms.
