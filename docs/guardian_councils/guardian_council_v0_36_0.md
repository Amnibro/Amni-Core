# Guardian Council — v0.36.0 "Queue"
**Date:** 2026-04-19
**Task:** Ship 7 data/messaging-tier daemons — the async backbone behind the web tier.

## Candidate modules
1. **mariadb.c/h** — RDBMS daemon alt to postgres (MySQL dialect: dbs, tables, stmts)
2. **mongodb.c/h** — document store daemon (collections, BSON-ish docs)
3. **elasticsearch.c/h** — full-text search daemon (indexes, docs, query hits)
4. **rabbitmq.c/h** — AMQP message broker daemon (queues, producers, consumers)
5. **kafka.c/h** — log-based broker daemon (topics, partitions, offsets)
6. **zookeeper.c/h** — hierarchical coordination daemon (znodes, ephemeral flag)
7. **etcd.c/h** — distributed KV coordinator (keys, revisions, watches)

## Guardians

### Architect — BUILD
Daemon-level tier peers. Only `core_broker.h` exists at the generic IPC layer — zero collision with AMQP/log brokers. All 7 are fixed-size arrays, no heap, per the established pattern.

### Sentinel — BUILD
Each module exposes typed rejection counters: dup-name, unknown, full, plus domain (rabbitmq: no-consumer-drop, kafka: offset-past-end, zk: znode-path-missing, etcd: cas-mismatch). Observability is first-class.

### Scholar — BUILD
These are the default data/messaging layer behind any Linux Mint server workload. mariadb/mongodb/elasticsearch cover relational/document/search; rabbitmq/kafka cover sync-point vs. log semantics; zookeeper/etcd cover coordination/leader-election. Complete tier.

### Engineer — BUILD
Budget: each ≤ ~70 LOC .c + ~30 LOC .h, same as v0.35.0. Expected +90-100 tests.

### Pathfinder — BUILD
Projection: 3322 + ~95 ≈ **3417 passes / 0 fails**. Cadence intact.

## Vote
**5-0 BUILD.**
