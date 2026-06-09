# Guardian Council v1.8.3 — Bitcoin-L2 Sentinel Tier
Date: 2026-04-20

## Lineup
1. stacks_sbtc_gw (stsb, cap) — Stacks sBTC peg-in cap
2. merlin_chain_gw (merl, EQ 0x3E71u) — Merlin Chain BRC-20 pin
3. bevm_bridge_gw (bvmb, bitmap) — BEVM BTC-bridge component bitmap
4. bob_rollup_gw (bbrl, cap) — BOB hybrid rollup cap
5. rootstock_rsk_gw (rtsk, EQ 0xC05Cu) — Rootstock RSK merge-mine pin
6. botanix_spiderchain_gw (btsp, bitmap) — Botanix spiderchain bitmap
7. citrea_zk_gw (ctrz, cap) — Citrea zk-rollup batch cap

## Council Proposals
- **Architect**: Qualifier pivots lock in disambiguation — stacks→stacks_sbtc (stackstorm live), bob→bob_rollup (bob_builder live). Rotation cap-EQ-bitmap×2+cap holds.
- **Sentinel**: All hex 0-9/A-F, unique vs prior tiers. EQ pins 0x3E71u, 0xC05Cu pass literal check.
- **Scholar**: Bitcoin-L2 is the natural next corridor after DEX-Perps — Stacks/Rootstock are canonical merge-mine/peg families; Merlin/BEVM/BOB/Botanix/Citrea round out the 2025-26 live set.
- **Engineer**: Fixed-size structs, zero heap, typed rejected_<term>_<prefix> counters, ternary gates throughout. No new DIR vars needed — all src/kernel.
- **Pathfinder**: Expect +33 passes (3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33). 12129 → 12162.

## Majority
Unanimous 5/5 ship. No dissent, no tie.
