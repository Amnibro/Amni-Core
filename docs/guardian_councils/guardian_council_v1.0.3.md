# Guardian Council v1.0.3 — Hyperparameter Optimization
## Architect
Trial-cap / space-range / worker-cap / budget-range / observation-pin / trial-pod-cap / acq-mask — cap/range/pin/bitmap mix across 7 HPO platforms.
## Sentinel
`optg` taken by optimizely_gw → optuna_gw pivots to `opng`. `ktg` taken by kata_gw → katib_gw pivots to `ktbg`. All bases (optuna/hyperopt/ray_tune/nni/sigopt/katib/skopt) free.
## Scholar
Optuna caps trials per study. Hyperopt space dim range. Ray Tune parallel worker cap. NNI experiment budget range. SigOpt observation pinned length. Katib Kubernetes trial pod cap. scikit-optimize acquisition-function bitmap.
## Engineer
7 .h/.c pairs, ternary rejection, typed rejected_* counters, zero heap.
## Pathfinder
Next: v1.0.4 → Model Serving (torchserve_gw, tfserving_gw, tritonserver_gw, bentoml_gw, seldon_gw, kserve_gw, mosec_gw).
## Decision
All five concur. Ship.
