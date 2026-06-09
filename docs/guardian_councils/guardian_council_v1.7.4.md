# Guardian Council v1.7.4 — FHE-confidential sentinel tier

## Proposed lineup (7 modules, cap/EQ/bitmap rotation)
1. automata_prover_gw (atpv) — cap — automata_attest_cap
2. integritee_worker_gw (itwk) — EQ 0x17E4u — integritee_shard_pin
3. fairblock_fbe_gw (fbfb) — bitmap 0x3Fu — fairblock_fbe_mask
4. inco_fhevm_gw (infh) — cap — inco_fhevm_cap
5. fhenix_fhe_gw (fhfh) — EQ 0xFEE1u — fhenix_fhe_pin
6. sunscreen_fhe_gw (snfh) — bitmap 0x1Fu — sunscreen_fhe_mask
7. zama_concrete_gw (zmcn) — cap — zama_concrete_cap

## Architect
Covers full FHE/confidential-compute stack: Automata (attestation), Integritee (TEE shards), Fairblock (FBE), Inco/Fhenix/Sunscreen (FHE compute), Zama Concrete (FHE toolkit). Complements v1.7.3 MPC/TEE without overlap. APPROVE.

## Sentinel
Hex pins: 0x17E4u (integritee), 0xFEE1u (fhenix) — 0-9 A-F only. Masks clean. APPROVE.

## Scholar
Pre-check: 0 prefix + 0 filename collisions. Clean sweep. APPROVE.

## Engineer
cap-EQ-bitmap-cap-EQ-bitmap-cap = 33 passes. 11832→11865. APPROVE.

## Pathfinder
Seeds v1.7.5+ with intent/keeper/privacy-adjacent candidates still open. APPROVE.

## Verdict
5/5 APPROVE. Ship v1.7.4.
