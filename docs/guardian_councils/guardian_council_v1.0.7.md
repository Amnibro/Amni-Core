# Guardian Council v1.0.7 — Distributed Training
## Architect
ZeRO-stage-cap / TP-degree-range / shard-cap / pipeline-mask / mesh-pin / bucket-range / algo-mask — each framework's core parallelism knob.
## Sentinel
deepspeed.h reserved → deepspeed_gw pivot. All other 6 bases free. All 7 prefixes clean.
## Scholar
DeepSpeed ZeRO stages 0-3 cap. Megatron-LM tensor parallel degree range. FSDP shard param count cap. Colossal-AI pipeline stage bitmap. Alpa device mesh shape pinned. Horovod allreduce bucket range. BaguaSys optimizer algorithm bitmap.
## Engineer
7 .h/.c pairs, typed rejected_* counters, ternary rejection, zero heap.
## Pathfinder
Next: v1.0.8 → Fine-Tuning Libraries (peft_gw, lora_gw, qlora_gw, axolotl_gw, trl_gw, unsloth_gw, llama_factory_gw).
## Decision
All five concur. Ship.
