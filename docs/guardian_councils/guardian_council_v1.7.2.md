# Guardian Council v1.7.2 — ZK-rails sentinel tier

## Proposed lineup (7 modules, cap/EQ/bitmap rotation)
1. miden_stark_gw (mdst) — cap — miden_trace_cap (pivoted from risc_zero collision)
2. sp1_succinct_gw (spsc) — EQ 0x5B1Au — sp1_proof_pin
3. plonky_trace_gw (plnk) — bitmap 0x3Fu — plonky_trace_mask
4. halo_circuit_gw (hlct) — cap — halo_circuit_cap
5. nova_folding_gw (nvfd) — EQ 0x0AFAu — nova_fold_pin
6. groth_snark_gw (grth) — bitmap 0x1Fu — groth_proof_mask
7. stone_prover_gw (stnp) — cap — stone_proof_cap

## Architect
Covers major ZK prover rails: Miden (STARK VM), SP1 (zkVM), Plonky (recursion), Halo (circuit), Nova (folding), Groth16 (SNARK), Stone (StarkWare's). Full prover-tech coverage. APPROVE.

## Sentinel
Hex pins: 0x5B1Au (sp1 → letter-spelling SB1A allowed, all hex-legal), 0x0AFAu (nova hint, all hex). Bitmap masks clean. APPROVE.

## Scholar
Pivot applied: risc_zero → miden_stark. 6 other candidates clean. sp1_gw exists but sp1_succinct_gw is distinct filename + spsc prefix. APPROVE.

## Engineer
Rotation cap-EQ-bitmap-cap-EQ-bitmap-cap = 33 passes. 11766→11799. APPROVE.

## Pathfinder
ZK-rails tier seeds v1.7.3+ recursion/aggregation extensions (potential Boojum/Risc0-Bonsai-variant/Pico tiers). APPROVE.

## Verdict
5/5 APPROVE. Ship v1.7.2.
