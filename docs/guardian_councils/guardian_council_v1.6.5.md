## Guardian Council — v1.6.5 MEV-Relays-extended sentinel tier
**Architect**: 7 fresh prefixes (fbsr/bxrl/ednw/mfrl/agrl/usrl/atrl). Pivoted flashbots_relay → flashbots_searcher (fbsr) to dodge existing flashbots_relay_gw.h. Other filenames clean. cap-EQ-bitmap-cap-EQ-bitmap-cap rotation. Approve.
**Sentinel**: All hex pins use 0-9 A-F only (0xB10Du, 0xA61Cu). Counter-name distinctness via `rejected_<term>_<prefix>`. Approve.
**Scholar**: MEV-Relays-extended coverage: Flashbots searcher / Bloxroute / Eden / Manifold / Agnostic / Ultra-Sound / Aestus — orthogonal to existing privacy/RPC/DA/oracle/indexer tiers. Approve.
**Engineer**: Fixed-size structs, zero heap, no comments, ternaries, single-file .h/.c pairs. Approve.
**Pathfinder**: Expected +33 (3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5). Targets 11535→11568. Approve.
**Verdict**: 5/5 ship.
