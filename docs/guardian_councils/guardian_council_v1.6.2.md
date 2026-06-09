# Guardian Council v1.6.2 — Indexer-libs tier
## Proposal
7 sentinel shims: thegraph_substreams (tgss cap), covalent_goldrush (cvgr EQ 0x901Du), dune_simulator (dnsm bitmap), flipside_shareql (fpsq cap), goldsky_mirror (gkmr EQ 0x601Du), sentio_trace (snto bitmap), alchemy_subgraphs (alsg cap). Rotation: cap/EQ/bitmap/cap/EQ/bitmap/cap.
## Votes
- Architect: APPROVE — indexer/analytics domain orthogonal to oracle tier.
- Sentinel: APPROVE — typed counters; hex pins 0-9/A-F clean (0x901Du, 0x601Du).
- Scholar: APPROVE — TheGraph/Covalent/Dune/Flipside/Goldsky/Sentio/Alchemy span 7 production indexers.
- Engineer: APPROVE — fixed-size struct, zero heap.
- Pathfinder: APPROVE — tier target 11436→11469 (+33); 62nd consecutive tier.
## Decision
UNANIMOUS — ship v1.6.2.
