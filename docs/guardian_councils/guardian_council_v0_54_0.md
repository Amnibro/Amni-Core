# Guardian Council — v0.54.0 "Cache"
**Date:** 2026-04-19
**Tier:** Cache/KV (redis_ttl, memcached, keydb, dragonfly, aerospike, hazelcast, ignite)
**Baseline:** 4761 passes / 0 failures (v0.53.0 "Workflow")
**Headers pre-tick:** 406

## Motion
BUILD 7 cache/KV modules.

## Pre-check
- `redis.h` pre-exists (`amni_redis_*`, size/init only) — ship `redis_ttl.h` with `amni_rdt_*` prefix for the TTL-expiry axis (the load-bearing Redis invariant not yet modeled).
- memcached, keydb, dragonfly, aerospike, hazelcast, ignite: new. 0 real collisions.

## Guardians
- **Architect:** BUILD. Workflow tier composed queue/stream/RPC; Cache tier is the *fast-path read layer* that lets everything above go fast. TTL expiry (rdt), slab-class fit (memcached), keyspace notify (keydb), threading-mode (dragonfly), namespace ACL (aerospike), near-cache coherence (hazelcast), affinity partition (ignite). Each module models the axis that makes the real product distinctive.
- **Sentinel:** BUILD. Each rejection axis is semantic: rejected_ttl_expired (rdt), rejected_slab_oversize (memcached), rejected_listener_missing (keydb), rejected_wrong_thread (dragonfly), rejected_ns_forbidden (aerospike), rejected_stale_near_cache (hazelcast), rejected_affinity_miss (ignite).
- **Scholar:** BUILD. Memcached slab allocator *really* rejects items > class max — authentic. Hazelcast near-cache invalidation via version vector mirrors real product. Ignite affinity ensures colocation — one-bit partition match models the key concept.
- **Engineer:** BUILD. Dragonfly thread-owner check is one compare. TTL uses same `now+ttl` pattern as tempo/materialize. Projection: **4820 ±15** (+59).
- **Pathfinder:** BUILD. After Cache, natural tiers: DB (postgres, mysql, sqlite, cockroach, yb, scylla, clickhouse), Search (elasticsearch, opensearch, solr, meilisearch, typesense, tantivy, sonic), Object (minio, s3, rados, garage, seaweedfs, juicefs, gcs).

## Vote
**5-0 BUILD.** Projection 4820 passes / 0 fails.
