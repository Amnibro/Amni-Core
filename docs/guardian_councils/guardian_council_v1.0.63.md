# Guardian Council v1.0.63 — Pruning Libs
## Architect
Ship 7 pruning shims with mixed shapes: module-cap, recipe-pin, mask-cap, threshold-pin, channel-mask, lookahead-cap, saliency-mask.
## Sentinel
Hard-reject zero, over-cap, outside-mask, mismatch-pin. Typed rejection counters per module.
## Scholar
Three prefix pivots: torch_pruning tprg→tpng (typer collision), structured_pruning stpg→spng (stackpath collision), snip snpg→snig (snowplow collision). All filenames clean.
## Engineer
Standard 14-file write batch. Expect 8499 → 8532 / 0 (+33 passes).
## Pathfinder
Next tier nominee (v1.0.64): **Knowledge Distillation Libs** — distillation_gw, fitnets_gw, deepkd_gw, hinton_kd_gw, attention_transfer_gw, similarity_kd_gw, contrastive_kd_gw.
## Decision
5–0 ship with 3 prefix pivots. Proceed.
