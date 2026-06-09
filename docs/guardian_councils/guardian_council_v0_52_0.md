# Guardian Council — v0.52.0 "Queue"
**Date:** 2026-04-19
**Tier:** Queue/RPC (rabbitmq_exchange, grpc_gw, thrift, nsq, zeromq, activemq, beanstalkd)
**Baseline:** 4669 passes / 0 failures (v0.51.0 "Stream")
**Headers pre-tick:** 392

## Motion
BUILD 7 queue/RPC modules with distinct Sentinel flavors.

## Pre-check
- `rabbitmq.h` pre-exists with `amni_rmq_*` prefix — this tick ships `rabbitmq_exchange.h` with `amni_rmqx_*` prefix (exchange-binding is the unmodeled RMQ axis anyway; pre-existing `rmq` covers publish/consume).
- grpc_gw, thrift, nsq, zeromq, activemq, beanstalkd: all new. 0 real collisions.

## Guardians
- **Architect:** BUILD. Stream tier handled flows; Queue tier handles *handoffs*. Exchange binding (rmqx), service-method registry (grpc_gw), schema-version (thrift), ephemeral channel (nsq), socket-pair type (zmq), selector-match (amq), tube reservation (bns).
- **Sentinel:** BUILD. Each rejection axis is semantic, not just size: rejected_binding_unresolved (rmqx), rejected_method_unknown (grpc_gw), rejected_schema_version (thrift), rejected_channel_closed (nsq), rejected_pattern_mismatch (zmq), rejected_selector_mismatch (amq), rejected_job_reserved (bns).
- **Scholar:** BUILD. ZeroMQ socket patterns (REQ/REP, PUB/SUB, PUSH/PULL) have strict pair rules in the real protocol — modeling pattern_mismatch is authentic. Thrift schema versioning mirrors its IDL evolution policy.
- **Engineer:** BUILD. Beanstalkd job-reservation needs small state (queued/reserved/buried), naturally ~12 LOC. Projection: **4730 ±15** (7 × ~9 asserts = +63, landing near 4732).
- **Pathfinder:** BUILD. After Queue, natural tiers: Workflow (airflow, argo, temporal, cadence, prefect, dagster, nomad), Cache (redis, memcached, keydb, dragonfly, aerospike, hazelcast, ignite), DB (postgres, mysql, sqlite, cockroach, yb, scylla, clickhouse). Momentum holds.

## Vote
**5-0 BUILD.** Projection 4730 passes / 0 fails.
