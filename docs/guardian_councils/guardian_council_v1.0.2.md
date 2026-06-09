# Guardian Council v1.0.2 — ML Experiment Tracking
## Pivot Rationale
Pathfinder's v1.0.2 Time Series DB slate (influxdb/timescale/questdb/victoriametrics/m3db/druid/kdb) collided at pre-check: influxdb_gw, m3db_gw, victoriametrics_gw already shipped; influxdb.h, questdb.h, timescale.h, kdb.h occupy base names. Tier pivots to ML Experiment Tracking: mlflow_gw, wandb_gw, neptune_gw, comet_gw, clearml_gw, dvc_gw, sacred_gw.
## Architect
Run-cap / sweep-range / metric-key-pin / asset-mime-allowlist / task-depth / stage-range / hash-pin — mirrors prior CDP / analytics shape.
## Sentinel
All seven gates enforce typed rejected_* counters. `wbg` prefix collides with wasabi_gw → pivot to `wdbg`. Base collisions for mlflow/wandb/dvc resolved via `_gw` suffix.
## Scholar
MLflow caps runs per experiment. W&B sweeps have artifact size budgets. Neptune metric keys pinned length. Comet asset mimes bitmapped. ClearML task trees depth-capped. DVC pipelines stage-range bounded. Sacred config hashes length-pinned.
## Engineer
7 .h/.c pairs, single-call Sentinel, zero heap, fixed-size, ternary rejection.
## Pathfinder
Next: v1.0.3 → Hyperparameter Optimization (optuna_gw, hyperopt_gw, ray_tune_gw, nni_gw, sigopt_gw, katib_gw, skopt_gw).
## Decision
All five guardians concur. Ship.
