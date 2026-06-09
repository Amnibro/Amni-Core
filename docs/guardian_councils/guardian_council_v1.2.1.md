# Guardian Council v1.2.1 — Restaking Protocol Libs

**Date:** 2026-04-19
**Target:** 10083 → 10116 (+33 passes)

## Lineup (cap/EQ/bitmap rotation)
1. eigenlayer_gw (eigg) — cap — operator_count_cap
2. karak_gw (krkg) — EQ — dss_id_pin 0xCAFEu
3. symbiotic_gw (symg) — bitmap — vault_type_mask
4. babylon_gw (bblg) — cap — finality_provider_cap
5. etherfi_gw (etfg) — EQ — node_id_pin 0xE7F1u
6. renzo_gw (rnzg) — bitmap — lst_type_mask
7. kelp_gw (klpg) — cap — lrt_count_cap

## Architect
Restaking lane is mostly virgin — eigenda exists (different layer: data availability, not restaking core). Liquid staking primitives (lido/rocketpool/frax/fraxether/swellnetwork) shipped in v1.0.98 don't overlap with restaking. CLEAN SWEEP — first zero-pivot tier in 5 cycles.

## Sentinel
All 7 files fresh, all 7 prefixes (eigg/krkg/symg/bblg/etfg/rnzg/klpg) zero matches. Hex pins 0xCAFEu and 0xE7F1u use 0-9 A-F only (CAFE is famously valid hex; E7F1 is arbitrary).

## Scholar
EigenLayer (foundational restaking + AVS), Karak (multi-asset restaking + DSS), Symbiotic (modular shared security), Babylon (Bitcoin restaking), ether.fi (LRT + native restaking), Renzo (LRT aggregator), Kelp (rsETH LRT). Strong cross-chain coverage (ETH + BTC + multi-asset).

## Engineer
Same shape, same ceremony. Append to Makefile after jito_gw.c. test_kernel.c 3-edit sequence after test_jito_gw. Compile via @file response-file (1502 srcs).

## Pathfinder
Forward horizon: v1.2.2 RWA tier (Centrifuge/Maple/Goldfinch/Ondo/Backed/RealT/Tangible) or AVS-specific tier (EigenDA-already shipped/Lagrange/AltLayer/Espresso/Witness-Chain/Brevis/Predicate).

## Decision
**UNANIMOUS SHIP** — zero pivots; cleanest sweep since v1.1.2.
