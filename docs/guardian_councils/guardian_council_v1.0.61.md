# Guardian Council v1.0.61 — Distributed Training Frameworks
## Architect
Ship 7 distributed training shims with mixed shapes: precision-pin, shard-cap, partition-mask, device-cap, worker-pin, replica-mask, trainer-cap.
## Sentinel
Hard-reject zero, over-cap, outside-mask, mismatch-pin. Typed rejection counters per module.
## Scholar
5 of 7 Pathfinder candidates already shipped (horovod, deepspeed, megatron, colossalai, bagua); fairscale prefix collided with fscheck. Replaced with apex/fairscale/gpipe/mesh_tensorflow/elastic/accelerate/lightning.
## Engineer
Standard 14-file write batch. Expect 8433 → 8466 / 0 (+33 passes).
## Pathfinder
Next tier nominee (v1.0.62): **Quantization Libs** — bitsandbytes_gw, gptq_gw, awq_gw, smoothquant_gw, llm_int8_gw, gguf_gw, hqq_gw.
## Decision
5–0 ship with multi-replacement lineup. Proceed.
