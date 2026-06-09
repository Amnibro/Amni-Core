# Guardian Council v1.0.74 - Oracle Libs
Date: 2026-04-19
Nominees: chainlink_gw, band_gw, pyth_gw, api3_gw, tellor_gw, umbrella_gw, dia_gw
- **Architect**: Oracle layer complements Bridge (v1.0.73) and DEX (v1.0.71) cleanly. Approve.
- **Sentinel**: Zero collisions — `clhg`, `bndg`, `pthg`, `ap3g`, `tllg`, `umbg`, `diag` all free. Filenames all new (bandwidth_gw owns `bwg`, python_rt is distinct). No pivots needed.
- **Scholar**: Shape mix = 3 cap (clhg feed, ap3g dAPI, diag pool) + 2 EQ-pin (bndg protocol, tllg reporter) + 2 bitmap (pthg price-feed, umbg layer). Asserts 5+4+5+5+4+5+5=33.
- **Engineer**: Fixed-size ternary gates, zero heap, typed rejected_* counters — identical cadence to v1.0.73.
- **Pathfinder**: After this, **v1.0.75 Stablecoin Libs** (usdc_gw, usdt_gw, dai_gw, frax_gw, liquity_gw, maker_gw, reserve_gw).
Majority: 5/5 approve. Proceed.
