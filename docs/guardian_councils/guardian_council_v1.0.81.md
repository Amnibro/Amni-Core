# Guardian Council — v1.0.81 L2 / Rollup Libs

**Scope:** Ship 7 L2/rollup sentinel shims: optimism_gw, arbitrum_gw, zksync_gw, starknet_gw, linea_gw, scroll_gw, base_gw. Expect 9093 → 9126 (+33) passes.

## Architect
Rotation pattern holds from prior tier: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: optimism (opmg cap sequencer-count), arbitrum (arbg EQ chain-id 0xA4B1), zksync (zksg bitmap proof-mask), starknet (stkg cap contract-count), linea (lneg EQ chain-id 0xE708), scroll (scrg bitmap circuit-mask), base (basg cap batch-count).

## Sentinel
Hex pins 0xA4B1u (arbitrum Arbitrum-One) and 0xE708u (linea) both use 0-9 A-F only — clean per hex-literal feedback memory. Bitmap masks default to 0xFFu (8-bit allowlist). Caps: opmg 24u, stkg 32u, basg 20u.

## Scholar
All seven are well-known L2/rollup systems with official chain IDs. Arbitrum One = 42161 = 0xA4B1. Linea Mainnet = 59144 = 0xE708. Verified from Chainlist consensus.

## Engineer
Same ceremony as v1.0.80: 14 .h/.c pairs (fixed-size, zero heap, ternaries, typed rejected_* counters), 7 Makefile appends, 7 test_kernel static fns + invocations. Expect +33 passes (3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33).

## Pathfinder
After this, **v1.0.82 Rollup-as-a-Service / Modular** (conduit_gw, caldera_gw, gelato_rollup_gw, stackr_gw, espresso_gw, celestia_gw, eigenda_gw).

**Verdict: Unanimous. Ship v1.0.81.**
