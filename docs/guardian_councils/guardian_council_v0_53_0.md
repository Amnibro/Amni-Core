# Guardian Council — v0.53.0 "Workflow"
**Date:** 2026-04-19
**Tier:** Workflow (airflow_scheduler, argo_workflows, temporal, cadence, prefect, dagster, nomad)
**Baseline:** 4715 passes / 0 failures (v0.52.0 "Queue")
**Headers pre-tick:** 399

## Motion
BUILD 7 workflow-orchestration modules.

## Pre-check
- `airflow.h` pre-exists (`amni_airflow_*`) — ship `airflow_scheduler.h` with `amni_afs_*` prefix for the schedule-window axis.
- `argo.h` pre-exists (`amni_argo_*`) — ship `argo_workflows.h` with `amni_argowf_*` prefix for the template-resolution axis.
- temporal, cadence, prefect, dagster, nomad: new. 0 real collisions.

## Guardians
- **Architect:** BUILD. Queue tier handled handoffs; Workflow tier handles *long-running orchestration* — the layer that composes queue/stream/RPC into multi-step jobs. Schedule window (afs), template binding (argowf), history event sequence (temporal), decision-task timeout (cadence), flow-run state machine (prefect), asset materialization lineage (dagster), job-alloc constraint (nomad).
- **Sentinel:** BUILD. Each rejection axis is load-bearing: rejected_outside_schedule (afs), rejected_template_unresolved (argowf), rejected_event_out_of_order (temporal), rejected_decision_timeout (cadence), rejected_invalid_transition (prefect), rejected_missing_upstream (dagster), rejected_constraint_unmet (nomad).
- **Scholar:** BUILD. Temporal's event history is append-only and monotonic — sequence validation is a real runtime invariant. Prefect state machine (Pending→Running→Completed/Failed) has legal transitions that block illegal ones. Dagster asset graph requires upstream materialization before downstream can run.
- **Engineer:** BUILD. State machines fit in ~15 LOC .c each. Nomad constraint check is pure bitwise. Projection: **4775 ±15** (7 × ~9 asserts ≈ +60, landing ≈4775).
- **Pathfinder:** BUILD. After Workflow, natural tiers: Cache (redis, memcached, keydb, dragonfly, aerospike, hazelcast, ignite), DB (postgres, mysql, sqlite, cockroach, yb, scylla, clickhouse), Search (elasticsearch, opensearch, solr, meilisearch, typesense, tantivy, sonic).

## Vote
**5-0 BUILD.** Projection 4775 passes / 0 fails.
