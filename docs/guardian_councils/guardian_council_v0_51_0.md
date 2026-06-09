# Guardian Council — v0.51.0 "Stream"
**Date:** 2026-04-19
**Tier:** Stream/CDC (kafka_streams, flink_jobmgr, materialize, debezium, redpanda, pulsar, nats_jetstream)
**Baseline:** 4620 passes / 0 failures (v0.50.0 "Trace")
**Headers pre-tick:** 385

## Motion
BUILD 7 stream-processing + CDC modules, fixed-size arrays, typed rejection counters, single-file .h/.c pairs.

## Pre-check
- `kafka.h` pre-exists (amni_kafka_*) — kafka_streams uses distinct `amni_ks_*` prefix.
- `flink.h` pre-exists (amni_flink_*) — flink_jobmgr uses distinct `amni_fjm_*` prefix.
- Other 5 names new. 0 real collisions.

## Guardians
- **Architect:** BUILD. Stream tier is the natural sibling to Trace — observability (v0.50) watches *what ran*, Stream (v0.51) watches *what flows*. Sentinel flavors: topology DAG (ks), slot/task bind (fjm), view-freshness (mz), offset-monotonic (dbz), partition-leader (rp), tenant-quota (pls), durable-ack (njs). Diverse enough to keep each module carrying its own weight.
- **Sentinel:** BUILD. Each rejection axis is state-shaped, not just size-shaped — prevents the tier from collapsing into 7 variants of "array full". ks rejected_topology_cycle, fjm rejected_slot_exhausted, mz rejected_stale_view, dbz rejected_offset_regress, rp rejected_leader_absent, pls rejected_quota_exceeded, njs rejected_ack_missing.
- **Scholar:** BUILD. Debezium and kafka_streams have real offset/topology semantics in the wild; modeling them as state machines here tracks the reference behavior closely. Materialize's "freshness window" mirrors the real incremental-view staleness concept.
- **Engineer:** BUILD. ~10 LOC/.c on average, single-file pairs, no heap. Fits the pattern. Est +80 passes (≈7 funcs × ~11 asserts). Projection: **4700 ±10**.
- **Pathfinder:** BUILD. Milestone momentum is real — don't break cadence. v0.52 naturally becomes Queue/RPC tier (rabbitmq, grpc_gw, thrift, nsq, zeromq, activemq, beanstalkd) if Stream lands clean.

## Vote
**5-0 BUILD.** Projection 4700 passes / 0 fails.
