# Guardian Council v1.0.62 — Quantization Libs
## Architect
Ship 7 quantization shims with mixed shapes: scale-cap, outlier-pin, tensor-mask, block-cap, bit-width-pin, codebook-mask, outlier-cap.
## Sentinel
Hard-reject zero, over-cap, outside-mask, mismatch-pin. Typed rejection counters per module.
## Scholar
3 of 7 Pathfinder candidates already shipped (bitsandbytes, gptq, awq); exllama also pre-shipped. Final: smoothquant/llm_int8/gguf/hqq/quanto/aqlm/spqr — covers SOTA quant techniques (per-channel, outlier-aware, codebook-based, sparse).
## Engineer
Standard 14-file write batch. Expect 8466 → 8499 / 0 (+33 passes).
## Pathfinder
Next tier nominee (v1.0.63): **Pruning Libs** — torch_pruning_gw, sparseml_gw, lottery_ticket_gw, magnitude_pruning_gw, structured_pruning_gw, lookahead_pruning_gw, snip_gw.
## Decision
5–0 ship with 3-way replacement lineup. Proceed.
