---
version: v1.4.2
tier: Zk-Prover / Co-Processor Libs
date: 2026-04-19
---

# Guardian Council v1.4.2 — Zk-Prover / Co-Processor

## Architect
Four bases already shipped (risc_zero/rscg, lagrange/lagg, axiom/axmg, brevis/brvg). Ship 7 zk-prover/co-processor variants: risc_zero_bonsai, succinct_sp1, snarkos_coprocessor, lagrange_zk, axiom_zk, brevis_zk, herodotus_zk.

## Sentinel
Grep confirms zero collisions on rzbn/scs1/snco/lgzk/axzk/brzk/hrdt. Filename globs confirm all 7 variant files fresh. Counter field names rejected_bonsai_rzbn / rejected_sp1_scs1 / rejected_snarkosmask_snco / rejected_zkproof_lgzk / rejected_zkquery_axzk / rejected_brzkmask_brzk / rejected_storageproof_hrdt distinct. Hex pins 0x5B11u and 0xA210u use 0-9 A-F only.

## Scholar
Risc Zero Bonsai = hosted zkVM proving service. Succinct SP1 = RISC-V zkVM for general-purpose proving. SnarkOS Coprocessor = Aleo-style off-chain execution. Lagrange ZK = big-data ZK Coprocessor. Axiom ZK = historical Ethereum state query ZK. Brevis ZK = omnichain smart-computation prover. Herodotus ZK = cross-chain storage-proof prover.

## Engineer
Shape rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap → 33 test delta. Targets 10776 → 10809.

## Pathfinder
Majority holds. Ship v1.4.2. Next: v1.4.3 — ZK-Identity / Private-Credentials Libs (polygon_id, worldcoin_orb, semaphore_protocol, humanode_bio, sismo_connect, disco_xyz, gitcoin_passport).

## Locked Lineup
1. risc_zero_bonsai_gw — rzbn — cap — bonsai_proof / rejected_bonsai_rzbn
2. succinct_sp1_gw — scs1 — EQ 0x5B11u — sp1_proof / rejected_sp1_scs1
3. snarkos_coprocessor_gw — snco — bitmap — snarkos_exec / rejected_snarkosmask_snco
4. lagrange_zk_gw — lgzk — cap — zk_proof / rejected_zkproof_lgzk
5. axiom_zk_gw — axzk — EQ 0xA210u — zk_query / rejected_zkquery_axzk
6. brevis_zk_gw — brzk — bitmap — brevis_proof / rejected_brzkmask_brzk
7. herodotus_zk_gw — hrdt — cap — storage_proof / rejected_storageproof_hrdt
