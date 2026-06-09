---
version: v1.4.1
tier: MEV / Block-Building Libs
date: 2026-04-19
---

# Guardian Council v1.4.1 — MEV / Block-Building

## Architect
Two base MEV modules already shipped (flashbots_gw/fbtg, mev_boost_gw/mvbg). Ship 7 builder/relay variants covering the block-building stack: flashbots_relay, mev_boost_relay, titan_builder, rsync_builder, beaverbuild, bob_builder, eden_rpc. All 7 filenames and prefixes are fresh.

## Sentinel
Grep confirms zero collisions on fbrg/mbrg/titb/rsbg/bvbg/bbbg/edng. Filename globs confirm all 7 variant files fresh. Counter field names rejected_fbrelay_fbrg / rejected_boostrelay_mbrg / rejected_titanmask_titb / rejected_rsyncblock_rsbg / rejected_beaverblock_bvbg / rejected_bobmask_bbbg / rejected_edenreq_edng distinct. Hex pins 0xB005u and 0xBE7Eu use 0-9 A-F only.

## Scholar
Flashbots Relay = MEV-Share relay layer. MEV-Boost Relay = PBS relay (Flashbots/bloXroute/Eden aggregated). Titan Builder = high-frequency builder. Rsync Builder = public rsync.build builder. Beaverbuild = builder.beaverbuild.org. BoB Builder = Builder-of-Block pool. Eden RPC = Eden Network's priority RPC.

## Engineer
Shape rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap → 33 test delta. Targets 10743 → 10776.

## Pathfinder
Majority holds. Ship v1.4.1. Next: v1.4.2 — Zk-Prover / Co-Processor Libs (risc_zero, succinct_sp1, snarkos_coprocessor, lagrange_zk, axiom_zk, brevis_zk, herodotus_zk).

## Locked Lineup
1. flashbots_relay_gw — fbrg — cap — fb_relay / rejected_fbrelay_fbrg
2. mev_boost_relay_gw — mbrg — EQ 0xB005u — boost_relay / rejected_boostrelay_mbrg
3. titan_builder_gw — titb — bitmap — titan_block / rejected_titanmask_titb
4. rsync_builder_gw — rsbg — cap — rsync_block / rejected_rsyncblock_rsbg
5. beaverbuild_gw — bvbg — EQ 0xBE7Eu — beaver_block / rejected_beaverblock_bvbg
6. bob_builder_gw — bbbg — bitmap — bob_block / rejected_bobmask_bbbg
7. eden_rpc_gw — edng — cap — eden_req / rejected_edenreq_edng
