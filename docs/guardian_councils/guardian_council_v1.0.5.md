# Guardian Council v1.0.5 — Inference Engines
## Architect
Provider-mask / workspace-range / device-mask / compute-unit-cap / delegate-cap / forward-pin / layer-range — hardware-aware Sentinels per engine.
## Sentinel
All 7 bases free (tensorrt_llm.h distinct from tensorrt_gw). All 7 prefixes clean.
## Scholar
ONNX Runtime provider bitmap (CPU/CUDA/DML/ROCm). TensorRT workspace memory range. OpenVINO device allowlist (CPU/GPU/VPU). CoreML compute unit enum cap. TFLite delegate count cap. MNN forward-type pinned. NCNN layer count range.
## Engineer
7 .h/.c pairs, typed rejected_* counters, ternary rejection, zero heap.
## Pathfinder
Next: v1.0.6 → GPU Compute APIs (cuda_gw, rocm_gw, metal_gw, vulkan_gw, opencl_gw, sycl_gw, openacc_gw).
## Decision
All five concur. Ship.
