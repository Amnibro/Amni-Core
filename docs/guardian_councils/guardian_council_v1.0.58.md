# Guardian Council v1.0.58 — AutoML Frameworks
## Architect
Ship 7 AutoML sentinel shims with mixed cap/bitmap/EQ shapes balancing search-space gates: estimator-cap, predictor-pin, leaderboard-cap, pipeline-mask, trial-cap, searcher-mask, encoder-pin.
## Sentinel
Hard-reject zero inputs and over-cap/outside-mask/mismatch-pin values. Typed rejection counters per module; ternary one-liners only.
## Scholar
Naming preserves AutoML library lineage: askg/aglg/h2mg/tptg/akrg/flmg/ldwg. nni dropped (collision with shipped nni_gw.h v?). Ludwig replaces nni — Uber's declarative AutoML, encoder_pin matches its config-driven encoder selection.
## Engineer
Standard 14-file write batch; reuse existing extract_srcs.awk + Scoop clang. Expect 8334 → 8367 / 0 (+33 passes).
## Pathfinder
Next tier nominee (v1.0.59): **NAS Frameworks** — nasnet_gw, enas_gw, darts_gw, proxyless_gw, fbnet_gw, mnasnet_gw, ofa_gw.
## Decision
5–0 ship with nni→ludwig swap. Proceed.
