# Guardian Council — v0.42.0 "Learn"

**Convened:** 2026-04-19
**Scope:** Add 7 ML-tier daemon modules: mlflow, kubeflow, ray, dvc, wandb, jupyter, tensorboard
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "mlflow|kubeflow|^ray|dvc|wandb|jupyter|tensorboard"
→ 0 collisions (322 headers total)
```

## Proposals

### Architect — BUILD
v0.41.0 Flow moved *data*; v0.42.0 Learn consumes that data for model training. Natural next concentric ring — ML tier is the direct downstream of the big-data pipeline tier. Experiment tracking (mlflow, wandb), orchestration (kubeflow), distributed compute (ray), data/model versioning (dvc), interactive notebooks (jupyter), visualization (tensorboard) cover the canonical ML stack.

### Sentinel — BUILD
mlflow has run status {ACTIVE→FINISHED|FAILED} with metric log gated by ACTIVE; kubeflow has parent-finished gate for pipeline components (DAG like argo/airflow); ray has actor-started gate (task rejected on DEAD actor); dvc has stage dep-tracking (rejected_dep_missing); wandb has run {RUNNING→FINISHED} log gate; jupyter has kernel {IDLE↔BUSY} state (rejected_kernel_busy); tensorboard has logdir-required gate (rejected_no_logdir).

### Scholar — BUILD
1:1 Linux daemon parity — mlflow server, kubeflow pipelines, ray head node, dvc tracker, wandb agent, jupyter kernel gateway, tensorboard web. All seven ship in common ML distributions (Anaconda, PyPI).

### Engineer — BUILD
Same shape. ~12-16 T() per module × 7 = **~95 new assertions**. Projection: 3972 + 95 ≈ **4067 passes / 0 fails**.

### Pathfinder — BUILD
After Learn, v0.43.0 Edge tier (mosquitto, hivemq, coap, lorawan, zigbee, modbus, opcua) — IoT/edge protocols feed sensor data into the Flow/Learn stack. Council decides next tick.

## Module manifest
- **mlflow.c/h** — 16 experiments × 32 runs × status {ACTIVE→FINISHED|FAILED}. metric log gated by ACTIVE.
- **kubeflow.c/h** — 16 pipelines × 32 components × parent-finished DAG gate.
- **ray.c/h** — 16 actors × 32 tasks. actor state {DEAD→ALIVE}; task rejected on DEAD.
- **dvc.c/h** — 16 stages × 16 deps × 16 outs. run requires all deps tracked.
- **wandb.c/h** — 16 projects × 32 runs × status {RUNNING→FINISHED}. log gated by RUNNING.
- **jupyter.c/h** — 16 notebooks × 32 cells × kernel state {IDLE↔BUSY}. execute rejected on BUSY.
- **tensorboard.c/h** — 16 logdirs × 32 events. write rejected without logdir.

## Target
3972 → ~4067 passes / 0 fails.
