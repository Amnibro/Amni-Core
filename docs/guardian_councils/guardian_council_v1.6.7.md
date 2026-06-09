## Guardian Council — v1.6.7 Sequencer-libs sentinel tier
**Architect**: 7 fresh prefixes (esht/atsq/rdsq/rmsq/moct/krsq/sgsq). Pivoted espresso_seq → espresso_hotshot (esht) to dodge existing espresso_sequencer_gw.h. Other filenames clean. cap-EQ-bitmap-cap-EQ-bitmap-cap rotation. Approve.
**Sentinel**: All hex pins use 0-9 A-F only (0xA571u, 0xC0CCu). Counter-name distinctness via `rejected_<term>_<prefix>`. Approve.
**Scholar**: Sequencer-libs coverage: Espresso HotShot / Astria / Radius / Rome / Madara orchestrate / Karnot / Surge — orthogonal to existing tiers. Approve.
**Engineer**: Fixed-size structs, zero heap, no comments, ternaries, single-file .h/.c pairs. Approve.
**Pathfinder**: Expected +33 (3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5). Targets 11601→11634. Approve.
**Verdict**: 5/5 ship.
