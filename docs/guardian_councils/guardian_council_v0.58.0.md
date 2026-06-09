# Guardian Council v0.58.0 "Timeseries"

## Proposals
- **Architect**: 7 pairs: influxdb, timescale, prometheus_tsdb, victoria_metrics, questdb, kdb, m3.
- **Sentinel**: retention window (idb), chunk range (tsc), scrape cadence (ptsdb), compression ratio (vm), partition bounds (qdb), timestamp monotonic (kxt), shard rollup (m3).
- **Scholar**: Collisions caught — `keydb.h` owns `amni_kdb_*` → rename kdb module to `amni_kxt_*`. `prometheus.h` (amni_prom_*) distinct from ptsdb. vmem uses amni_frame_*/amni_addr_*, so `amni_vm_*` safe.
- **Engineer**: No comments, no blanks, ternaries, typed counters.
- **Pathfinder**: After timeseries → Graph (neo4j, dgraph, janusgraph, arangodb, tigergraph, nebula, terminusdb).

## Decision
Unanimous ship with kxt rename.
