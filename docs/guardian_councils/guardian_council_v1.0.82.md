# Guardian Council — v1.0.82 Rollup-as-a-Service / Modular

**Scope:** Ship 7 RaaS/modular sentinel shims: conduit_gw, caldera_gw, gelato_rollup_gw, stackr_gw, espresso_gw, celestia_gw, eigenda_gw. Expect 9126 → 9159 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: conduit (cndg cap rollup-count), caldera (cldg EQ chain-id), gelato_rollup (glrg bitmap stack-mask), stackr (stcg cap micro-rollup-count), espresso (espg EQ sequencer-pin), celestia (cesg bitmap namespace-mask), eigenda (egdg cap blob-count).

## Sentinel
Collision check: **clsg is taken by colossalai_gw** — pivot celestia to cesg (clean). Hex pins: caldera 0xCA1Du (CALD → hex-safe), espresso 0xE5B0u (ESPR → hex-safe). Masks default 0xFFu. Caps: cndg 16u, stcg 24u, egdg 32u.

## Scholar
All seven are real rollup infra / modular DA systems. Celestia & EigenDA are DA layers (blob-namespace, blob-count make sense). Conduit/Caldera/Gelato/Stackr/Espresso are RaaS or shared-sequencer providers.

## Engineer
Same ceremony as v1.0.81: 14 .h/.c pairs (fixed-size, zero heap, ternaries, typed rejected_* counters), 7 Makefile appends, 7 test_kernel static fns + invocations. Expect +33 passes.

## Pathfinder
After this, **v1.0.83 Decentralized Storage Libs** (ipfs_gw, arweave_gw, filecoin_gw, sia_gw, storj_gw, swarm_gw, crust_gw).

**Verdict: Unanimous. Ship v1.0.82.**
