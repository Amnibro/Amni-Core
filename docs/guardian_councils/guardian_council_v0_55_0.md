# Guardian Council — v0.55.0 "DB"
**Date:** 2026-04-19
**Tier:** Database (postgres_xid, mysql, sqlite, cockroach, yb, scylla, clickhouse)
**Baseline:** 4806 passes / 0 failures (v0.54.0 "Cache")
**Headers pre-tick:** 413

## Motion
BUILD 7 database modules.

## Pre-check
- `postgres.h` pre-exists (`amni_pg_*`, connect/begin) — ship `postgres_xid.h` with `amni_pgx_*` for the XID-wraparound axis (the load-bearing PG invariant not yet modeled).
- `crewai.h` owns `amni_cr_*` — cockroach uses `amni_crdb_*` to avoid collision.
- mysql (`amni_my_*`), sqlite (`amni_sql_*`), yb (`amni_yb_*`), scylla (`amni_scylla_*`), clickhouse (`amni_ch_*`): all new. 0 real collisions.

## Guardians
- **Architect:** BUILD. Cache was fast-path reads; DB is the *system of record*. XID wraparound (pgx), storage engine bind (my), WAL ordering (sql), raft leader (crdb), tablet shard (yb), vnode token range (scylla), merge-tree part bound (ch). Each module models its product's distinguishing invariant.
- **Sentinel:** BUILD. Rejection axes: rejected_xid_wraparound (pgx), rejected_engine_mismatch (my), rejected_wal_out_of_order (sql), rejected_leader_absent (crdb), rejected_shard_mismatch (yb), rejected_out_of_range (scylla), rejected_part_bound_violation (ch).
- **Scholar:** BUILD. Postgres XID wraparound is a *real* and historically painful invariant. SQLite WAL mandates monotonic frame numbers. Scylla token ranges are [start, end) half-open intervals — the real model.
- **Engineer:** BUILD. Projection: **4866 ±15** (+60).
- **Pathfinder:** BUILD. After DB, tiers ahead: Search (elasticsearch, opensearch, solr, meilisearch, typesense, tantivy, sonic), Object (minio, s3, rados, garage, seaweedfs, juicefs, gcs), Graph (neo4j, dgraph, janusgraph, arangodb, tigergraph, nebula, terminusdb).

## Vote
**5-0 BUILD.** Projection 4866 passes / 0 fails.
