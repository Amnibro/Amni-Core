# Guardian Council — v0.67.0 Safety/Guardrails Tier

**Candidates**: nemo_guardrails, guardrails_ai, llamaguard_gw, presidio, lmguard, rebuff, promptinject_gw
**Pre-check**: 0 filename + 0 prefix collisions against 497 headers. Prefix set: ngd/gra/lgd/psd/lmg/rbf/pig.

## Architect
Each safety module gets exactly one invariant. Allowlist (nemo rail, presidio PII sensitivity inverted), hash-pin (guardrails validator), threshold (llamaguard verdict ≤ max), ordered sequence (lmguard scanner chain), secret-token match (rebuff canary), deny-list bitmap (promptinject). Every module tracks `accepted` + typed `rejected_*` exactly once.

## Sentinel
Denying is the primary concern. ngd rejected_rail_denied, gra rejected_validator_hash, lgd rejected_verdict_exceeded, psd rejected_sensitive_entity, lmg rejected_chain_out_of_order, rbf rejected_canary_mismatch, pig rejected_injection_signature. Counters match the real failure mode — "what went wrong, specifically".

## Scholar
Real-world anchors: NeMo Guardrails (NVIDIA) is YAML rails matched against flow policies; Guardrails AI validates LLM output against Pydantic/RAIL schemas; LlamaGuard is a classifier that scores prompts and responses; Presidio (Microsoft) detects/redacts PII by entity class; LLM Guard runs an ordered scanner pipeline; Rebuff uses canary tokens to detect prompt-injection exfil; PromptInject (the attack bench) — we model a deny-list gateway that blocks known injection signatures.

## Engineer
lmguard chain: cursor advances only on next_expected idx; regress or skip rejects. Presidio: bitmap of *sensitive* classes; if detected class ∩ sensitive ≠ 0 → reject (inverse of giskard). Rebuff canary: single u32 token compared verbatim. Promptinject deny bitmap: match = reject.

## Pathfinder
Post-Safety, Observability next (langfuse, helicone, phoenix, lunary, literal_ai, openllmetry, datadog_llm), then RAG infra (unstructured, llmwhisperer, marker, layoutparser, colbert_retrieval, splade_index, pyserini).

## Decision
Ship all 7 unchanged. Prefix set clean. Unanimous.
