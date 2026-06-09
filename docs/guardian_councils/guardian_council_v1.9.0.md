# Guardian Council v1.9.0 — ZK-Coprocessor-Extended Sentinel Tier
Date: 2026-04-20

## Lineup
1. powdr_vm_gw (pwdr, cap) — Powdr zkVM compile cap
2. lurk_proof_gw (lurk, EQ 0x1B4Cu) — Lurk zkVM proof pin
3. valida_stark_gw (vald, bitmap) — Valida zkVM STARK bitmap
4. boundless_order_gw (bndl, cap) — Boundless (RiscZero proof-market) order cap
5. zkm_mips_gw (zkmi, EQ 0x21B5u) — zkMIPS proof pin
6. lasso_lookup_gw (lsso, bitmap) — Lasso lookup argument bitmap
7. hypernova_fold_gw (hypn, cap) — HyperNova folding-scheme cap

## Council Proposals
- **Architect**: Opens v1.9.x fresh. ZK-Coprocessor-Extended slots still open — risc_zero/sp1/jolt/nexus/miden/plonky core shipped, but powdr/lurk/valida/boundless/zkm/lasso/hypernova all unclaimed.
- **Sentinel**: Hex 0x1B4Cu (lurk), 0x21B5u (zkmi) — 0-9/A-F only, unique vs prior tiers.
- **Scholar**: 2025-26 zk-coprocessor stack: RiscZero Boundless (proof market), Powdr/Lurk/Valida/zkMIPS (zkVMs), Lasso (lookup), HyperNova (folding).
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12360 → 12393. Opens 1.9.x line.

## Majority
Unanimous 5/5 ship.
