# Guardian Council — v1.0.99 Perpetuals / Derivatives DEX Libs

**Date:** 2026-04-19
**Tier:** 7 `_gw` sentinel shims — perpetual / derivative DEXes. (Last tier before v1.1.0!)

## Candidates (after heavy substitution)
- kwenta_gw (kwtg) — Kwenta market-count cap
- level_gw (lvlg) — Level Finance LVL-token equality pin
- hyperliquid_gw (hlqg) — Hyperliquid order-type bitmap
- vertex_gw (vrtg) — Vertex Protocol subaccount-count cap
- injective_gw (injg) — Injective market-ID equality pin
- vela_gw (velg) — Vela Exchange position-type bitmap
- ragetrade_gw (rtgg) — Rage Trade vault-count cap

## Collision sweep
Default lineup (gmx/dydx/perpetualprotocol/gains/kwenta/level/hyperliquid) had 4 pre-existing files: `gmx_gw` (gmxg), `dydx_gw` (dydg), `perpetual_gw` (ppxg), `gains_network_gw` (gngg). All 4 dropped.
Backup perp candidates: `drift_gw` (drfg), `apex_gw` (apxg), `mango_gw` (mngg) also already present. Also dropped.
Prefix collisions forced additional pivots: gnsg→graph_nets, mmkg→metamask, apxg→apex(ML), drtg→darts, hypg→hyperscan.
Final 7 (kwtg/lvlg/hlqg/vrtg/injg/velg/rtgg) all clean on final sweep. Hex pins 0x1EE1u (level token — all valid hex), 0x1D7Eu (injective market — all valid hex).

## Guardian proposals
- **Architect:** Pattern rotation cap/EQ/bitmap/cap/EQ/bitmap/cap held. ✓
- **Sentinel:** Category coverage preserved despite 7-of-7 "obvious" candidate substitutions — Kwenta (Synthetix), Level (LP perps), Hyperliquid (HL chain), Vertex (hybrid CEX/DEX), Injective (orderbook L1), Vela (Fantom), Rage Trade (delta-neutral/ETH).
- **Scholar:** Pre-existing perp modules (gmx/dydx/perpetual/gains/drift/apex/mango) already cover majors — new tier extends to second-layer/appchain perps.
- **Engineer:** Expected delta: 9687 → 9720 (+33). Compile via clang `@file` response-file.
- **Pathfinder:** Milestone tier — v1.1.0 next. Candidate: major version bump could pivot to v1.1.0 NFT Marketplaces Libs (blur_gw, opensea_gw, x2y2_gw, looksrare_gw, magiceden_gw, tensor_gw, element_gw) OR go to v1.0.100 Insurance Libs (nexusmutual_gw, coverprotocol_gw, unslashed_gw, insurace_gw, armor_gw, bridge_mutual_gw, tidal_gw) first.

**Vote:** 5-0 proceed.
