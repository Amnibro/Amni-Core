# Guardian Council v1.2.0 — MEV / Solver Infra Libs

**Date:** 2026-04-19
**Target:** 10050 → 10083 (+33 passes) — minor-version roll to 1.2.0

## Lineup (cap/EQ/bitmap rotation)
1. cow_protocol_gw (cwpg, pivot from cowg→cowswap) — cap — solver_count_cap
2. uniswapx_gw (unxg) — EQ — filler_id_pin 0x4F11u
3. mev_share_gw (mvsg) — bitmap — hint_type_mask
4. suave_gw (svag) — cap — kettle_count_cap
5. mev_blocker_gw (mvkg, pivot from mvbg→mev_boost) — EQ — block_id_pin 0xB10Cu
6. oneinch_fusion_gw (oifg) — bitmap — resolver_type_mask
7. jito_gw (jtog, substitute for flashbots — Solana MEV-relay) — cap — bundle_count_cap

## Architect
MEV/solver lane is mature — flashbots/cowswap/uniswap/oneinch/mev_boost all pre-existed. Pivoted cow_protocol from prefix cowg→cwpg, mev_blocker from mvbg→mvkg, dropped flashbots (substituted with Jito for Solana coverage). Same sentinel shape; minor-version roll signals categorical pivot from blockchain primitives toward execution-infra.

## Sentinel
Sweep clean: cow_protocol/uniswapx/mev_share/suave/mev_blocker/oneinch_fusion/jito files all return zero matches. Hex pins 0x4F11u, 0xB10Cu (0-9 A-F discipline). Two prefix pivots, one substitution.

## Scholar
CoW Protocol (batch auctions + solver competition), UniswapX (filler-driven order flow), MEV-Share (matchmaker for searcher hints), SUAVE (privacy-preserving execution), MEV-Blocker (private-pool RPC), 1inch Fusion (resolver-based limit orders), Jito (Solana validator-MEV relay).

## Engineer
Same shape, same ceremony. Append to Makefile after gravity_bridge_gw.c. test_kernel.c 3-edit sequence after test_gravity_bridge_gw. Compile via @file response-file (1495 srcs).

## Pathfinder
Forward horizon: v1.2.1 RWA tier (Centrifuge/Maple/Goldfinch/Ondo/Backed/RealT/Tangible) or Restaking tier (EigenLayer/Karak/Symbiotic/Babylon/Pendle/etherfi/Renzo).

## Decision
**UNANIMOUS SHIP** — pivots clean, ceremony unchanged.
