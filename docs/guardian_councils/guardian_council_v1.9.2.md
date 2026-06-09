# Guardian Council v1.9.2 — Indexer-Data-Infra Sentinel Tier
Date: 2026-04-20

## Lineup
1. subsquid_archive_gw (ssqa, cap) — Subsquid archive cap
2. ponder_event_gw (pndr, EQ 0xE6E4u) — Ponder event pin
3. envio_hyperindex_gw (envh, bitmap) — Envio HyperIndex bitmap
4. graph_substream_gw (grss, cap) — The Graph Substreams cap
5. space_time_proof_gw (sptp, EQ 0x5714u) — Space and Time proof pin
6. dune_echo_gw (dnec, bitmap) — Dune Echo real-time bitmap
7. flipside_crypto_gw (flcr, cap) — Flipside Crypto analytics cap

## Council Proposals
- **Architect**: Indexer-Data-Infra corridor has most bases open: subsquid/ponder/envio/space_and_time/the_graph clean. goldsky/covalent/alchemy/dune_simulator/flipside_shareql shipped — dune_echo and flipside_crypto are distinct products with unique prefixes. graph_substream distinct from graph_nets (ML library).
- **Sentinel**: Hex 0xE6E4u (ponder), 0x5714u (sptp) — 0-9/A-F only, unique vs prior tiers.
- **Scholar**: 2025-26 indexer stack: Subsquid/Ponder/Envio (modern indexers), The Graph Substreams (streaming), Space and Time (ZK-proven DB), Dune Echo (real-time), Flipside Crypto (analytics).
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12426 → 12459. Extends 1.9.x line.

## Majority
Unanimous 5/5 ship.
