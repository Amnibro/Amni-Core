# Guardian Council v1.6.0 — Data-Availability tier (60th-tier milestone)
## Proposal
7 sentinel shims: celestia_da (cldv cap), eigenda_blob (egbl EQ 0xE16Au), avail_da (avda bitmap), near_da (nrda cap), eip4844_blob (ep48 EQ 0x4844u), espresso_sequencer (espq bitmap), ankr_da (akda cap). Rotation: cap/EQ/bitmap/cap/EQ/bitmap/cap. Side-steps 3 existing base variants (celestia_gw/cesg, eigenda_gw/egdg, espresso_gw/espg).
## Votes
- Architect: APPROVE — DA layer orthogonal to L2 rollup execution; filename suffixes disambiguate from existing base variants.
- Sentinel: APPROVE — typed counters; hex pins 0-9/A-F clean (0xE16Au, 0x4844u — 4844 honors EIP-4844 numeral directly).
- Scholar: APPROVE — Celestia/EigenDA/Avail/NEAR-DA/4844-blob/Espresso/Ankr span 7 production DA networks.
- Engineer: APPROVE — fixed-size struct, zero heap, single-file .h/.c pair.
- Pathfinder: APPROVE — 60th consecutive tier (v1.0.91→v1.6.0); target 11370→11403 (+33).
## Decision
UNANIMOUS — ship v1.6.0 milestone.
