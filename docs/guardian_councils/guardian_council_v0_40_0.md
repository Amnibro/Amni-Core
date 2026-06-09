# Guardian Council — v0.40.0 "Pipeline"

**Convened:** 2026-04-19
**Scope:** Add 7 CI/CD daemon modules: jenkins, gitlab_ci, buildbot, drone, tekton, argo, circle_ci
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "jenkins|gitlab|buildbot|drone|tekton|argo|circle"
→ 0 collisions (308 headers total)
```

## Proposals

### Architect — BUILD
v0.39.0 Build produced the artifacts; v0.40.0 Pipeline is what runs those builds at scale. CI/CD daemons on Linux Mint: jenkins, gitlab-runner, buildbot, drone, tekton, argo, circleci are all first-class.

### Sentinel — BUILD
Each CI system has status state machines (queued→running→success/failed). Each gets rejected_bad_status and rejected_completed-twice counters. Argo's DAG gives us parent-node-unfinished rejection.

### Scholar — BUILD
Real daemons map 1:1 — jenkins runs job queues, gitlab-ci runs pipeline-stage-job hierarchies, buildbot has builders, drone/tekton/argo are k8s-native step/task/dag runners, circleci runs workflows.

### Engineer — BUILD
Same shape, fixed-array. ~15 T() per module × 7 = **~105 new assertions**. Projection: 3756 + 105 ≈ **3860 passes / 0 fails**.

### Pathfinder — BUILD
After Pipeline, v0.41.0 candidates: data-pipeline tier (airflow, spark, flink, hadoop, hive, presto, nifi) or ML tier (mlflow, kubeflow, ray, dvc, wandb, jupyter, tensorboard). Council decides next tick.

## Module manifest
- **jenkins.c/h** — 16 jobs × 32 builds × status machine.
- **gitlab_ci.c/h** — 16 pipelines × 32 jobs.
- **buildbot.c/h** — 16 builders × 32 builds.
- **drone.c/h** — 16 pipelines × 32 step-sequenced steps.
- **tekton.c/h** — 16 pipeline runs × 32 task runs.
- **argo.c/h** — 16 workflows × 32 DAG nodes (parent-finished gate).
- **circle_ci.c/h** — 16 workflows × 32 jobs.

## Target
3756 → ~3860 passes / 0 fails.
