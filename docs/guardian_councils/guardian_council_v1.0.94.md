# Guardian Council — v1.0.94 Prediction Market Libs

## Scope
Seven sentinel `_gw` shims for decentralized prediction markets: polymarket_gw, augur_gw, omen_gw, azuro_gw, zeitgeist_gw, gnosis_futarchy_gw, manifold_gw.

## Guardians

### Architect — APPROVE
Same fixed-size struct, typed rejected counter, single gate function as 41 prior tiers.

### Sentinel — APPROVE
Pre-flight sweep: **zero prefix collisions**, **zero filename collisions**. All 7 prefixes (plmg, augg, omng, azrg, ztgg, gftg, mnfg) and all 7 filenames clean on first check. Hex pins 0xA067u (augur universe) and 0x2E16u (zeitgeist asset) digit+A-F only.

### Scholar — APPROVE
- **polymarket**: Polymarket CLOB-based binary prediction markets — cap on market_count.
- **augur**: Augur REP-forked universes — EQ on universe_id_pin.
- **omen**: Omen conditional-token prediction markets — bitmap on outcome_type_mask.
- **azuro**: Azuro sports-betting LP pools — cap on pool_count.
- **zeitgeist**: Zeitgeist Polkadot parachain prediction assets — EQ on asset_id_pin.
- **gnosis_futarchy**: Gnosis futarchy branch-market governance — bitmap on branch_type_mask.
- **manifold**: Manifold play-money prediction questions — cap on question_count.

### Engineer — APPROVE
Rotation: cap / EQ / bitmap / cap / EQ / bitmap / cap = **33 assertions**. Target: 9522 → **9555**.

### Pathfinder — APPROVE
After v1.0.94 ships, next tier candidate: **v1.0.95 DEX Aggregator Libs** (1inch_gw, paraswap_gw, matcha_gw, cowswap_gw, kyberswap_gw, odos_gw, bebop_gw) — or sports-data oracle tooling.

## Vote
5/5 APPROVE with zero pivots. Proceed.
