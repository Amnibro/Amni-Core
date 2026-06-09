# Guardian Council — v1.7.9 12000-CROSSING Data-Availability Sentinel Tier

Date: 2026-04-20
Target: 11997 → 12030 (+33). **Crosses 12000 total passes.**

## Lineup (Cap/EQ/bitmap rotation)
1. celestia_blob_gw (clsb) — cap on Celestia blob-submission count
2. eigenda_operator_gw (egop) — EQ pin 0xEDBAu on EigenDA operator magic
3. avail_blob_gw (avbl) — bitmap on Avail blob kate-commit bits
4. near_shard_gw (nrsh) — cap on NEAR DA shard count
5. zerog_da_gw (zgda) — EQ pin 0x06DAu on 0G DA sampling magic
6. nubit_blob_gw (nubl) — bitmap on Nubit Bitcoin-secured blob bits
7. domicon_layer_gw (dmlr) — cap on Domicon DA layer count

## Collisions Resolved
- celestia_gw / celestia_da_gw shipped → celestia_blob_gw (subject: blob submission).
- eigenda_gw / eigenda_blob_gw shipped → eigenda_operator_gw (subject: operator).
- avail_da_gw shipped → avail_blob_gw.
- near_da_gw shipped → near_shard_gw.
- Prefix `dmcn` already used by dimo_connection_gw → domicon renamed to domicon_layer_gw (prefix dmlr).
- zerog/nubit/domicon bases all new.

## Guardians
1. **Architect** — DA is the connective tissue between rollups and base chains; deserves its own sentinel tier. Approve.
2. **Sentinel** — Prefixes (clsb/egop/avbl/nrsh/zgda/nubl/dmlr) digit-free; hex pins 0xEDBAu, 0x06DAu both unique and 0-9/A-F valid. Approve.
3. **Scholar** — Rotation cap-EQ-bitmap-cap-EQ-bitmap-cap honored. Approve.
4. **Engineer** — Shim pattern unchanged; fixed struct, zero heap, typed rejected counters. Approve.
5. **Pathfinder** — 12030 crosses 12000 — major milestone. Ship clean and stride onward. Approve.

**Verdict:** 5-0 GO. Ship the crossover.
