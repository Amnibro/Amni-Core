# Guardian Council v1.0.75 - Stablecoin Libs
Date: 2026-04-19
Nominees: usdc_gw, usdt_gw, dai_gw, frax_gw, liquity_gw, maker_gw, reserve_gw
- **Architect**: Stablecoin tier caps the DeFi/Oracle/Bridge arc. Approve.
- **Sentinel**: Zero collisions — `uscg`, `utdg`, `daig`, `frxg`, `lqtg`, `mkrg`, `rsvg` all free. No filename collisions.
- **Scholar**: Shape mix = 3 cap (uscg minter, frxg algo, rsvg basket) + 2 EQ-pin (utdg treasury, lqtg trove) + 2 bitmap (daig vault-type, mkrg collateral-type). Asserts 5+4+5+5+4+5+5=33.
- **Engineer**: Fixed-size ternary gates, zero heap, typed rejected_* counters — identical cadence to v1.0.74.
- **Pathfinder**: After this, **v1.0.76 Lending Libs** (compound_gw, venus_gw, benqi_gw, radiant_gw, morpho_gw, spark_gw, euler_gw).
Majority: 5/5 approve. Proceed.
