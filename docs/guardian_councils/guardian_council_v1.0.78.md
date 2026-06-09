# Guardian Council v1.0.78 - Perp / Derivatives Libs
Date: 2026-04-19
Nominees: dydx_gw, gmx_gw, perpetual_gw, gains_network_gw, synthetix_gw, drift_gw, mango_gw
- **Architect**: Perp/derivatives tier extends DeFi trading surface past spot DEX (v1.0.71) and yield aggregators (v1.0.77). Approve. Will cross **9000 passes** milestone.
- **Sentinel**: 1 collision — `sntg` owned by sentinel_gw. Pivot synthetix to `synxg`. Remaining prefixes clean. No filename collisions.
- **Scholar**: Shape mix = 3 cap (dydg market, gngg trader, mngg spot) + 2 EQ-pin (gmxg vault, synxg synth) + 2 bitmap (ppxg feed, drfg perp). Asserts 5+4+5+5+4+5+5=33.
- **Engineer**: Fixed-size ternary gates, zero heap, typed rejected_* counters — identical cadence to v1.0.77.
- **Pathfinder**: After this, **v1.0.79 MEV / Block-building Libs** (flashbots_gw, mev_boost_gw, cowswap_gw, searcher_gw, builder_gw, relay_gw, bundle_gw).
Majority: 5/5 approve. Proceed.
