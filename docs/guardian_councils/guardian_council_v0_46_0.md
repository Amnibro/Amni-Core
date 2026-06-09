# Guardian Council — v0.46.0 "Serve"
Date: 2026-04-19
Tier: AI inference-serving layer atop Chain settlement.
Modules (7): vllm, ollama, llama_cpp, triton_serve, tgi, comfyui, sglang

## Architect
BUILD. Each daemon = single .h/.c with bounded arrays. Engine state machines around request queue + KV-cache + model registry mirror real-world inference servers. Tier sits naturally above Chain: trustless settlement → trusted inference.

## Sentinel
BUILD. Seven distinct rejection-counter flavors:
- vllm: rejected_kv_full (paged-attention block exhaustion)
- ollama: rejected_model_not_loaded (registry lookup gate)
- llama_cpp: rejected_ctx_overflow (n_ctx token budget)
- triton_serve: rejected_no_backend (model→backend dispatch gate)
- tgi: rejected_queue_full (request queue depth)
- comfyui: rejected_node_unresolved (DAG topo-sort gate)
- sglang: rejected_no_prefix (radix-tree prefix-cache lookup)

## Scholar
BUILD. Names align with industry canon — vLLM, Ollama, llama.cpp, Triton Inference Server, HuggingFace TGI, ComfyUI, SGLang. Faithful to actual sentinels each project ships.

## Engineer
BUILD. Memory caps: vllm 64 KV blocks × 16 reqs, ollama 16 models × 32 reqs, llama_cpp ctx_max=2048, triton 16 models × 8 backends, tgi 32-deep queue, comfyui 32 nodes × 32 edges, sglang 64 prefix-tree entries. ~5KB static.

## Pathfinder
BUILD. Projection: 4266 → ~4330 passes / 0 fails. Per-module: vllm 9, ollama 8, llama_cpp 8, triton_serve 9, tgi 9, comfyui 10, sglang 11 = ~64 new T() assertions.

## Verdict: 5-0 BUILD
