# Guardian Council v1.0.6 — GPU Compute APIs
## Architect
SM-cap / wavefront-pin / threadgroup-range / queue-mask / workgroup-cap / selector-mask / loop-depth — hardware-dim Sentinels for each compute API.
## Sentinel
All 7 bases free (vulkan_icd.h distinct from vulkan_gw). All 7 prefixes clean.
## Scholar
CUDA caps SM counts. ROCm pins wavefront (64 CDNA / 32 RDNA). Metal threadgroup memory range. Vulkan queue family allowlist. OpenCL work-group size cap. SYCL selector bitmap. OpenACC parallel loop depth cap.
## Engineer
7 .h/.c pairs, typed rejected_* counters, zero heap, ternary rejection.
## Pathfinder
Next: v1.0.7 → Distributed Training (deepspeed_gw, megatron_gw, fsdp_gw, colossalai_gw, alpa_gw, horovod_gw, bagua_gw).
## Decision
All five concur. Ship.
