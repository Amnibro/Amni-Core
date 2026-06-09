# Guardian Council — v1.0.96 Cross-chain Bridge Libs

**Date:** 2026-04-19
**Tier:** 7 `_gw` sentinel shims — cross-chain bridges / message routers.

## Candidates (after substitution)
- across_gw (acsg) — Across Protocol swap-count cap
- connext_gw (cnxg) — Connext domain-ID equality pin
- celer_gw (clrg) — Celer cBridge chain-type bitmap
- debridge_gw (dbrg) — deBridge order-count cap
- allbridge_gw (abgg) — Allbridge token-ID equality pin
- lifi_gw (lfig) — LI.FI provider-type bitmap
- squidrouter_gw (sqrg) — Squid Router route-count cap

## Collision sweep — heavy rework
Original candidates (synapse/hop/stargate/wormhole/connext/celer/across) had FOUR existing files and THREE prefix collisions:
- `synapse_gw.h` exists (syng — validator pin)
- `hop_gw.h` exists (hpbg — bonder count cap)
- `stargate_gw.h` exists (stgg — pool count cap)
- `wormhole_gw.h` exists (wmhg — guardian count cap)
- `hopg` taken by hyperopt_gw, `acrg` taken by accelerate_gw
- Then swept: `nomad_gw.h`, `axelar_gw.h`, `multichain_gw.h` already exist — dropped
- `axlg` taken by axolotl_gw

Substitutions picked 7 CLEAN candidates with zero pre-existing files: across, connext, celer, debridge, allbridge, lifi, squidrouter. Hex pins 0xC0DEu (connext domain), 0xA11Bu (allbridge token) — both valid 0-9 A-F only.

## Guardian proposals
- **Architect:** Pattern rotation continuing cap/EQ/bitmap/cap/EQ/bitmap/cap. ✓
- **Sentinel:** Heavy collision field required 7-of-7 substitutions relative to "default" bridge names. All prefixes (acsg/cnxg/clrg/dbrg/abgg/lfig/sqrg) + filenames clean on final sweep. ✓
- **Scholar:** Substitute lineup still covers the bridging category — Across (optimistic bridging), Connext (messaging), Celer (liquidity), deBridge (cross-chain orders), Allbridge (multichain), LI.FI (aggregator-of-bridges), Squid (Axelar GMP router). Category coverage preserved.
- **Engineer:** Zero heap, fixed struct, ternary dispatch. Expected delta: 9588 → 9621 (+33).
- **Pathfinder:** Next tier candidates post-v1.0.96: v1.0.97 Yield Aggregator Libs (yearn_gw, convex_gw, beefy_gw, harvestfinance_gw, idle_gw, pickle_gw, badger_gw).

**Vote:** 5-0 proceed after substitution.
