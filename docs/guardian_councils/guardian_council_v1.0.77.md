# Guardian Council v1.0.77 - Yield Aggregator Libs
Date: 2026-04-19
Nominees: yearn_gw, harvest_gw, beefy_gw, convex_gw, idle_gw, autofarm_gw, pickle_gw
- **Architect**: Yield-aggregator tier layers above Lending (v1.0.76), Stablecoin (v1.0.75), DEX (v1.0.71). Approve.
- **Sentinel**: 1 collision — `atfg` owned by attention_transfer_gw. Pivot autofarm to `afmg`. Remaining prefixes clean. No filename collisions.
- **Scholar**: Shape mix = 3 cap (yrng vault, cvxg gauge, pklg jar) + 2 EQ-pin (hrvg strategy, idlg tranche) + 2 bitmap (beeg pool, afmg pool). Asserts 5+4+5+5+4+5+5=33.
- **Engineer**: Fixed-size ternary gates, zero heap, typed rejected_* counters — identical cadence to v1.0.76.
- **Pathfinder**: After this, **v1.0.78 Perp / Derivatives Libs** (dydx_gw, gmx_gw, perpetual_gw, gains_network_gw, synthetix_gw, drift_gw, mango_gw).
Majority: 5/5 approve. Proceed.
