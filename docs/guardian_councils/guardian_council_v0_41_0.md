# Guardian Council — v0.41.0 "Flow"

**Convened:** 2026-04-19
**Scope:** Add 7 data-pipeline daemon modules: airflow, spark, flink, hadoop, hive, presto, nifi
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "airflow|spark|flink|hadoop|hive|presto|nifi"
→ 0 collisions (315 headers total)
```

## Proposals

### Architect — BUILD
v0.40.0 Pipeline is CI of *code*; v0.41.0 Flow is pipelines of *data*. Natural next concentric ring. Batch (spark/hadoop/hive), streaming (flink/nifi), SQL engine (presto), workflow scheduler (airflow) cover the canonical big-data stack.

### Sentinel — BUILD
airflow has DAG parent-finished gate like argo; hadoop has replication-factor guard; spark has job → stage → task phase machine; flink job has {CREATED, RUNNING, SUSPENDED}; hive cuts metastore with db→table→partition scope; presto query must be submitted before results; nifi has processor-stopped gate for data drop.

### Scholar — BUILD
1:1 Linux daemon parity — airflow scheduler, spark-submit, flink job manager, hdfs namenode/datanode, hive-server, prestodb coordinator, nifi-flow. All seven ship in common big-data distributions.

### Engineer — BUILD
Same shape. ~15-18 T() per module × 7 = **~115 new assertions**. Projection: 3880 + 115 ≈ **3995 passes / 0 fails**.

### Pathfinder — BUILD
After Flow, v0.42.0 ML tier (mlflow, kubeflow, ray, dvc, wandb, jupyter, tensorboard) — ML is the direct consumer of data-pipeline outputs. Council decides next tick.

## Module manifest
- **airflow.c/h** — 16 DAGs × 32 tasks × dep-gate.
- **spark.c/h** — 16 apps × 32 tasks × {SUBMITTED, RUNNING, FINISHED}.
- **flink.c/h** — 16 jobs × 32 checkpoints × CREATED/RUNNING/SUSPENDED/FINISHED.
- **hadoop.c/h** — 16 files × 32 blocks × replication_factor across 8 datanodes.
- **hive.c/h** — 8 dbs × 32 tables × 32 partitions. scope gate.
- **presto.c/h** — 16 queries × {SUBMITTED, EXECUTING, DONE}. results gated by DONE.
- **nifi.c/h** — 16 processors + 32 flowfile queue. enqueue/dequeue; processor-stopped reject.

## Target
3880 → ~3995 passes / 0 fails.
