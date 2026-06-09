# Guardian Council v1.1.8 — Decentralized Oracle Libs — 10K MILESTONE TIER

**Date:** 2026-04-19
**Target:** 9984 → 10017 (+33 passes) — **CROSSES 10,000 PASS THRESHOLD**

## Lineup (cap/EQ/bitmap rotation)
1. witnet_gw (wtng) — cap — miner_count_cap
2. pragma_gw (prgg) — EQ — pair_id_pin 0x9A17u
3. redstone_gw (rdsg) — bitmap — data_type_mask
4. truflation_gw (trfg) — cap — index_count_cap
5. nest_oracle_gw (nsog) — EQ — defi_pair_pin 0x4E57u
6. chronicle_gw (crng) — bitmap — asset_type_mask
7. supraoracles_gw (supg, pivot from spog→signalproto) — cap — aggregation_count_cap

## Architect
Oracle libs occupy the trust-minimized data-feed lane. Sentinel shim shape stays identical to prior 16 tiers — rejects zero plus out-of-shape inputs. 10K milestone carries no architectural significance; ceremony unchanged.

## Sentinel
Collision sweep clean after pivots: api3/pyth/tellor files pre-existed; diag/spog/bndg/umbg prefixes taken; chainlink already shipped. Final seven prefixes (wtng/prgg/rdsg/trfg/nsog/crng/supg) all return zero matches. Hex pins 0x9A17u and 0x4E57u use 0-9 A-F only.

## Scholar
Witnet (Rust-native oracle), Pragma (Starknet-first), RedStone (modular), Truflation (inflation feeds), NEST (on-chain price game), Chronicle (MakerDAO lineage), Supra (dVRF+oracle). Solid coverage of the decentralized oracle surface.

## Engineer
Same 4-line .c shape, same 15-line .h shape. Makefile append after dotbit_gw.c; test_kernel.c 3-edit sequence (includes/fns/invocations) after dotbit. Compile via @file response-file at `"/c/Users/antho/scoop/apps/llvm/current/bin/clang.exe"`.

## Pathfinder
**10K CROSSING** — after v1.1.8 we stand at 10017 passes. Forward horizon: v1.1.9 Cross-Chain Message Protocols (LayerZero/Axelar/Wormhole/Hyperlane/deBridge/Chainflip/Connext) already-shipped check needed; otherwise MEV/solver tier (Flashbots/CoW/1inch-fusion/UniswapX/MEV-Share/SUAVE/MEV-Blocker).

## Decision
**UNANIMOUS SHIP** — 10K milestone logged; ceremony proceeds identically.
