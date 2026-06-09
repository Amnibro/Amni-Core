# Guardian Council v1.5.9 — Rollup-infra tier
## Proposal
7 sentinel shims: arbitrum_nitro (abnt cap), optimism_bedrock (opbd EQ 0x0B1Du), base_op_stack (bsop bitmap), blast_optimistic (bstm cap), metis_andromeda (mtad EQ 0xAD10u), boba_hybrid_compute (bbhc bitmap), zora_op_stack (zrop cap). Rotation: cap/EQ/bitmap/cap/EQ/bitmap/cap.
## Votes
- Architect: APPROVE — optimistic-rollup domain orthogonal to prior ZK-L2 tier.
- Sentinel: APPROVE — typed counters; hex pins 0-9/A-F clean (0x0B1Du, 0xAD10u).
- Scholar: APPROVE — Arbitrum/Optimism/Base/Blast/Metis/Boba/Zora span 7 major OP/optimistic rollups.
- Engineer: APPROVE — fixed-size struct, zero heap, single-file .h/.c pair.
- Pathfinder: APPROVE — tier target 11337→11370 (+33).
## Decision
UNANIMOUS — ship v1.5.9.
