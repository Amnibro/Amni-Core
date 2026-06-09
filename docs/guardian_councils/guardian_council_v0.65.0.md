# Guardian Council — v0.65.0 Prompt/Agent Tier

**Candidates**: guidance, instructor, autogen, semantic_kernel, griptape, promptflow, marvin
**Pre-check**: autogen already owned. Pivot autogen → letta (MemGPT lineage, memory-block agent framework). Zero collisions confirmed against 483 headers on final set.

## Architect
Sentinel-driven data planes: each module picks one integrity axis and makes that axis the whole type. guidance=grammar pin, instructor=schema pin, letta=memory-block TTL, semantic_kernel=plugin allowlist, griptape=tool schema pin, promptflow=DAG upstream gate, marvin=type coercion equality. Keep prefix table tidy: amni_gd/ins/lta/sk/grt/pfl/mrv — all short, all distinct.

## Sentinel
Every module needs a typed `rejected_*` counter and a positive counter. Grammar hash, schema hash, tool signature hash all match via equality; letta TTL via `now - last_touch_ts ≤ ttl`; semantic_kernel plugin via bitmap; promptflow via upstream executed flag; marvin via expected==observed type enum. Reject path must increment the named counter, not a generic one.

## Scholar
Prior-art mapping: guidance (Microsoft Guidance) does constrained gen via context-free grammars; instructor (jxnl) validates LLM output against Pydantic schemas; letta (MemGPT) uses tiered memory blocks with recall; semantic_kernel (MS) is plugin-registry-driven; griptape (Griptape AI) is tool-and-pipeline oriented; promptflow (MS) is a DAG of prompts/tools; marvin (Prefect) coerces LLM text into Python types. Each axis above is chosen to isolate the load-bearing invariant of the real system.

## Engineer
Stick to the shape: fixed arrays at 16, `init/register/act` pattern, ternary returns, single-line functions where possible, zero heap. For letta TTL, take `now` as a parameter — keep the module clock-free. For promptflow DAG, store executed[] flags and check parent before child.

## Pathfinder
After v0.65.0 Prompt/Agent, next natural tiers: Eval/Bench (ragas, trulens, deepeval, promptfoo, langsmith_eval, giskard, inspect_ai), then Safety/Guardrails (nemo_guardrails, guardrails_ai, llamaguard_gw, presidio, lmguard, rebuff, promptinject_gw).

## Decision
Ship 7: guidance, instructor, letta, semantic_kernel, griptape, promptflow, marvin. Unanimous.
