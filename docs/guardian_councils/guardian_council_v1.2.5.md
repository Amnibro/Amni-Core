# Guardian Council v1.2.5 — L2 Rollup Libs Tier

**Date:** 2026-04-19
**Target:** 10215 → 10248 (+33)
**Theme:** L2 rollup sentinels — mantle, blast, kroma, morph, fraxtal, mode_network, lisk

## Collision Sweep Outcome

Pre-existing (dropped from lineup): optimism_gw, arbitrum_gw, zksync_gw, linea_gw, scroll_gw, base_gw, starknet_gw, ink_gw, zora_gw, morpho_gw, linear_gw, modem_manager_gw.

Prefix collisions navigated: mntg→manticore, mtlg→metal, inkg→ink, zorg→zora, mngg→mango, antg→antlr.

Confirmed-fresh lineup: mantle (mtnl), blast (bltg), kroma (krmg), morph (mphg, distinct from morpho), fraxtal (fxtg), mode_network (mdng), lisk (lskg).

## Guardians

### Architect — "Anchor the core optimism-adjacent rollups first"
Mantle/Blast/Kroma form the OP-Stack triad. Keep them in slots 1–3 so test ordering echoes ecosystem lineage. Morph/Fraxtal/Mode_Network/Lisk round out the emerging L2 frontier.

### Sentinel — "Rotate the pattern strictly, no hybrids"
cap/EQ/bitmap/cap/EQ/bitmap/cap — yields exact 33 passes (5+4+5+5+4+5+5 = 33). No pattern drift. EQ pins: blast 0xB1A5u, fraxtal 0xFA11u. Hex literals 0-9 A-F only.

### Scholar — "Name rejection counters by domain semantics"
mantle→rejected_tvl, blast→rejected_yield, kroma→rejected_type, morph→rejected_sequencer, fraxtal→rejected_frax, mode_network→rejected_mode, lisk→rejected_node. Typed counters preserve audit trail.

### Engineer — "Write 14 files; append Makefile after mishti_gw.c; 3-edit test_kernel.c sequence"
Keep single-line .c pattern: init + verb + ternary. Clang @file response-file mandatory.

### Pathfinder — "Next horizon v1.2.6: account abstraction tier"
Safe/Argent/Biconomy/ZeroDev/Gelato/Pimlico/Stackup. Many likely pre-existed — collision sweep mandatory again.

## Decision (5-0)

Ship: mantle_gw (mtnl cap), blast_gw (bltg EQ 0xB1A5u), kroma_gw (krmg bitmap), morph_gw (mphg cap), fraxtal_gw (fxtg EQ 0xFA11u), mode_network_gw (mdng bitmap), lisk_gw (lskg cap).
