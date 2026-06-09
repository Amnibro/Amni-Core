---
tier: v1.0.51
theme: CRDT Libraries
date: 2026-04-19
---

# Guardian Council v1.0.51 — CRDT Libraries

## Slate (Pathfinder nomination carried forward from v1.0.50)

automerge_gw, yjs_gw, riak_crdt_gw, akka_crdt_gw, rocksdb_crdt_gw, antidote_gw, lseq_gw

## Prefixes (collision-checked)

- automerge_gw → `atmg`
- yjs_gw → `yjsg`
- riak_crdt_gw → `rkcg`
- akka_crdt_gw → `akcg`
- rocksdb_crdt_gw → `rdcg`
- antidote_gw → `atdg`
- lseq_gw → `lsqg`

Zero collisions.

## Sentinel shapes (5 cap/bitmap + 2 equality-pin = +33)

- automerge_gw (atmg): op_count_cap — rejected_op
- yjs_gw (yjsg): doc_pin — rejected_doc (EQ)
- riak_crdt_gw (rkcg): bucket_mask — rejected_bucket (bitmap)
- akka_crdt_gw (akcg): delta_count_cap — rejected_delta
- rocksdb_crdt_gw (rdcg): merge_count_cap — rejected_merge
- antidote_gw (atdg): txn_mask — rejected_txn (bitmap)
- lseq_gw (lsqg): position_pin — rejected_position (EQ)

## Guardians

- **Architect**: CRDT libs gate on op/delta/merge counts, bucket/txn bitmaps, doc/position pins. Clean shape mapping. Approve.
- **Sentinel**: 5 cap/bitmap + 2 EQ = +33. Approve.
- **Scholar**: All 7 prefixes clean; riak_crdt_gw (`rkcg`) distinct from any prior riak module. Approve.
- **Engineer**: Consistent pattern. Approve.
- **Pathfinder**: Next tier v1.0.52 should be **Time-Series Databases** (influxdb_gw, timescaledb_gw, questdb_gw, victoriametrics_gw, kdb_gw, tdengine_gw, druid_gw).

Majority: 5/5 approve. Proceed.
