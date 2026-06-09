# Guardian Council v0.64.0 "LLM Infra"

## Proposals
- **Architect**: Pivot set: lightllm, tensorrt_llm, lmdeploy, exllama, deepspeed, ctranslate2, nvidia_nim.
- **Sentinel**: distributed batch admission (ll), engine build hash pin (trtl), continuous batching slot (lmd), quant dtype match (xl), ZeRO stage monotonic (ds), target device (ct2), model registry allowlist (nim).
- **Scholar**: vllm/sglang/ollama/llama_cpp already shipped with distinct axes. 7 fresh prefixes clean vs 476 headers.
- **Engineer**: Zero comments/blanks, ternaries, typed rejection counters.
- **Pathfinder**: Next — Prompt/Agent (langchain exists, llamaindex exists, haystack, dspy exists; try guidance, instructor, crewai exists, autogen, semantic_kernel, griptape).

## Decision
Unanimous ship with pivot.
