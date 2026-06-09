# Guardian Council v1.2.3 — ZK Proving / Coprocessor Libs

**Date:** 2026-04-19
**Target:** 10149 → 10182 (+33 passes)

## Lineup (cap/EQ/bitmap rotation)
1. risc_zero_gw (rscg) — cap — segment_count_cap
2. sp1_gw (sp1g) — EQ — vk_id_pin 0x59C1u
3. jolt_gw (jltg) — bitmap — lookup_table_mask
4. nexus_gw (nxsg) — cap — prover_count_cap
5. brevis_gw (brvg) — EQ — circuit_id_pin 0xB9E5u
6. axiom_gw (axmg) — bitmap — query_type_mask
7. lagrange_gw (lagg) — cap — committee_count_cap

## Architect
ZK proving / coprocessor lane is virgin. nexusmutual_gw exists (insurance, v1.1.1) but distinct file/prefix from nexus_gw (zkVM). Second consecutive zero-pivot tier.

## Sentinel
Sweep clean: all 7 files fresh, all 7 prefixes (rscg/sp1g/jltg/nxsg/brvg/axmg/lagg) zero matches. Hex pins 0x59C1u and 0xB9E5u use 0-9 A-F only.

## Scholar
Risc Zero (RISC-V zkVM, Bonsai), SP1 (Succinct's RISC-V zkVM), Jolt (a16z's lookup-arg zkVM), Nexus (Nova-folding zkVM), Brevis (ZK coprocessor for historical state), Axiom (ZK coprocessor for on-chain queries), Lagrange (ZK committees + ZK MapReduce). Comprehensive proving-stack coverage.

## Engineer
Same shape, same ceremony. Append to Makefile after truefi_gw.c. test_kernel.c 3-edit sequence after test_truefi_gw. Compile via @file response-file (1516 srcs).

## Pathfinder
Forward horizon: v1.2.4 AVS-specific tier (AltLayer/Espresso/Witness-Chain/Predicate/Othentic/EigenDA-shipped/EOracle) or DA-layer tier (Celestia/Avail/EigenDA-shipped/NearDA).

## Decision
**UNANIMOUS SHIP** — second consecutive zero-pivot tier; ceremony unchanged.
