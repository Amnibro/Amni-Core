# Guardian Council v1.5.8 — ZK-rollup-libs tier
## Proposal
7 sentinel shims: linea_voyage (lnvy cap), scroll_canvas (srcn EQ 0x5C80u), zksync_era_era (zkre bitmap), starknet_madara (stmd cap), polygon_zkevm (pgzk EQ 0x92E4u), taiko_based (tkbs bitmap), mantle_zkrollup (mtzk cap). Rotation: cap/EQ/bitmap/cap/EQ/bitmap/cap.
## Votes
- Architect: APPROVE — rotation balanced, ZK-rollup domain orthogonal to intent/AA layers.
- Sentinel: APPROVE — typed counters (rejected_<term>_<prefix>); hex pins 0-9/A-F clean (0x5C80u, 0x92E4u).
- Scholar: APPROVE — Linea/Scroll/zkSync/Starknet/Polygon-zkEVM/Taiko/Mantle span 7 major ZK L2 ecosystems.
- Engineer: APPROVE — fixed-size struct, zero heap, single-file .h/.c pair, deterministic branch.
- Pathfinder: APPROVE — tier target 11304→11337 (+33) via 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5.
## Decision
UNANIMOUS — ship v1.5.8.
