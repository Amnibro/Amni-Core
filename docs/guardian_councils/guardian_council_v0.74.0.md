# Guardian Council v0.74.0 — Graph DBs Tier
- **Architect**: 7 single-file graph DB gateways. No heap, fixed counters.
- **Sentinel**: Per-module typed `rejected_*`: protocol-pin/query-depth/predicate-cap/edge-cap/vertex-type-cap/space-cap/cluster-cap.
- **Scholar**: 5 of 7 BASE filenames owned (neo4j/arangodb/dgraph/janusgraph/tigergraph). All 7 `_gw` filenames clean. Owned base prefixes (n4j/adb/dg/jg) avoided; chosen prefixes n4g/arg/dgg/jng/tgg/nbg/org all free.
- **Engineer**: Compiles under Scoop clang, ~5 lines per .c.
- **Pathfinder**: Next tier v0.75.0 — Workflow Orchestrators (airflow_gw, prefect_gw, dagster_gw, luigi_gw, kedro_gw, mage_gw, flyte_gw). Pre-check both axes; airflow/prefect/dagster likely owned.
**Vote**: 5/5 ship with `_gw` pivot.