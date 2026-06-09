# Guardian Council — v1.0.95 DEX Aggregator Libs

**Date:** 2026-04-19
**Tier:** 7 `_gw` sentinel shims — DEX aggregator routers/paths/sources.

## Candidates
- oneinch_gw (oneg) — 1inch aggregator swap-count cap
- paraswap_gw (prsg) — ParaSwap router-ID pin
- matcha_gw (mtcg) — Matcha (0x) source-type bitmap
- kyberswap_gw (kybg) — KyberSwap pool-count cap
- odos_gw (odsg) — Odos path-ID pin
- bebop_gw (bbpg) — Bebop maker-type bitmap
- jupiter_gw (jptg) — Jupiter Solana route-count cap

## Collision sweep
- `mchg` collided with `mocha_gw` (reporter pin) → pivot to `mtcg` ✓
- `cowswap_gw.h` already exists (v-prior tier) → substituted with `jupiter_gw` ✓
- `1inch_gw` filename rejected — C identifiers cannot start with digit → pivot filename to `oneinch_gw` and prefix to `oneg` ✓
- All other prefixes (oneg/prsg/kybg/odsg/bbpg/jptg) + filenames clean on first Grep/Glob sweep.

## Guardian proposals
- **Architect:** Pattern rotation continuing cap/EQ/bitmap/cap/EQ/bitmap/cap — matches v1.0.94 closing cap with oneinch opening cap. Clean rotation held. ✓
- **Sentinel:** Gate shapes invariant. Hex pins 0x0E17u (ParaSwap router — decimal 3607), 0x0D05u (Odos path — decimal 3333). Both valid hex (0-9 A-F only). ✓
- **Scholar:** DEX aggregators are cross-protocol routing liquidity. 1inch/Paraswap/Matcha are EVM-dominant; Jupiter is Solana-dominant; Bebop is RFQ-dominant; Odos is multichain path-optimizer. Mix covers the aggregation category.
- **Engineer:** Zero heap, fixed struct, ternary dispatch. 7 file-pair writes, 7 Makefile rows, 7 test_kernel edits. Expected delta: 9555 → 9588 (+33).
- **Pathfinder:** Next tier candidates post-v1.0.95: v1.0.96 Cross-chain Bridges Libs (synapse_gw, hop_gw, across_gw, stargate_gw, connext_gw, wormhole_gw, celer_gw).

**Vote:** 5-0 proceed. Zero dissent.
