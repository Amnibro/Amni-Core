# Guardian Council — v0.49.0 "Agent"
Date: 2026-04-19
Tier: Agent / orchestration layer atop Embed→Vector→Serve.
Modules (7): langchain, llamaindex, autogen, crewai, dspy, haystack, langgraph

## Architect
BUILD. Each framework = single .h/.c. Chains (langchain), document/query indexes (llamaindex), multi-agent conversation (autogen), role-based crews (crewai), declarative LM programs (dspy), pipeline graphs (haystack), stateful graphs with cycles (langgraph). Tier sits at the top of the AI stack: Embed → Vector → Serve → Agent.

## Sentinel
BUILD. Seven distinct rejection-counter flavors:
- langchain: rejected_chain_too_deep (step-depth budget)
- llamaindex: rejected_no_index (query-engine bind gate)
- autogen: rejected_unknown_recipient (agent registry route gate)
- crewai: rejected_role_unassigned (task→role binding)
- dspy: rejected_signature_mismatch (input-field arity check)
- haystack: rejected_component_missing (pipeline component dep)
- langgraph: rejected_cycle (DAG cycle detector)

## Scholar
BUILD. Names align with industry canon — LangChain, LlamaIndex, AutoGen (MS), CrewAI, DSPy (Stanford), Haystack (deepset), LangGraph (LC). Each ships exactly the sentinel modeled.

## Engineer
BUILD. Memory caps: langchain 16 chains × max-depth=8, llamaindex 8 indexes × 32 docs, autogen 8 agents × 32 msgs, crewai 8 crews × 16 roles × 16 tasks, dspy 8 programs × 8 input-fields, haystack 16 components × 16 edges, langgraph 16 nodes × 16 edges. ~6KB.

## Pathfinder
BUILD. Projection: 4463 → ~4540 passes / 0 fails. Per-module: lc 11, lli 9, ag 10, cr 11, dspy 10, hs 10, lg 11 = ~72 new T() assertions.

## Verdict: 5-0 BUILD
