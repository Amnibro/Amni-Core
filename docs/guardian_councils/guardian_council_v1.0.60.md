# Guardian Council v1.0.60 — Hyperparameter Tuning Libs
## Architect
Ship 7 HP tuning shims with mixed shapes: trial-cap, incumbent-pin, kernel-mask, tuner-cap, operation-mask, hyperparameter-pin, budget-cap.
## Sentinel
Hard-reject zero, over-cap, outside-mask, mismatch-pin. Typed rejection counters per module.
## Scholar
Significant collision pruning required. Dropped: scikit_optimize (skopt_gw shipped), ray_tune (shipped), sigopt (shipped), katib (shipped), wandb (shipped), comet (shipped), neptune (shipped), mlflow (shipped). Final lineup: ax/smac/gpyopt/kerastuner/polyaxon/talos/bohb.
## Engineer
Standard 14-file write batch. Expect 8400 → 8433 / 0 (+33 passes).
## Pathfinder
Next tier nominee (v1.0.61): **Distributed Training Frameworks** — horovod_gw, deepspeed_gw, fairscale_gw, megatron_gw, colossalai_gw, apex_gw, bagua_gw.
## Decision
5–0 ship with multi-replacement lineup. Proceed.
