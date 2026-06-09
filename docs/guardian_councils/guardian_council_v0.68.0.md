# Guardian Council — v0.68.0 LLM Observability Tier

**Candidates**: langfuse, helicone, phoenix, lunary, literal_ai, openllmetry, datadog_llm
**Pre-check**: 0 filename collisions. Prefix check: otel_collector already uses `amni_otel_` — openllmetry uses `amni_oll_` (distinct). Final prefix set: lfs/hlc/phx/lnr/lit/oll/ddl. All clean against 504 headers.

## Architect
Observability = identity + ordering + cardinality. Pick one axis per module. Tree structure (langfuse parent span), monotonic sequence (helicone request_id, lunary event seq), enum membership (phoenix span kind, openllmetry status), window (literal_ai thread_ts ≤ now), cap (datadog metric cardinality). Each integrates into the standard init/register/act shape.

## Sentinel
Reject precisely. lfs rejected_parent_unknown, hlc rejected_request_id_regress, phx rejected_span_kind_invalid, lnr rejected_event_seq_regress, lit rejected_thread_ts_future, oll rejected_status_invalid, ddl rejected_cardinality_cap. Positive counter named for the action (exported/recorded/accepted).

## Scholar
Langfuse models traces as trees with parent span refs; Helicone is a proxy assigning sequential request IDs; Arize Phoenix tracks OpenInference span kinds (INTERNAL/SERVER/CLIENT/PRODUCER/CONSUMER); Lunary sessions have ordered event logs; Literal AI requires thread timestamps to be past-or-present; OpenLLMetry layers on OTel with status OK/ERROR/UNSET — reject UNSET as unexported; Datadog imposes cardinality limits on custom metric tags.

## Engineer
Pheonix span kind: accept 1..5, reject 0 and >5. Openllmetry status: accept 1 (OK), reject 0 (UNSET) and 2 (ERROR) — keep a single positive/negative split. Langfuse: store n spans, parent=0 means root; parent=k requires k in set. Datadog: linear dedupe of tag hashes against cardinality cap.

## Pathfinder
After Observability, RAG Infra next (unstructured, llmwhisperer, marker, layoutparser, colbert_retrieval, splade_index, pyserini), then Embedding stores (sentence_transformers_gw, instructor_embeddings, cohere_embed, voyage_embed, nomic_embed, jina_embed, mistral_embed).

## Decision
Ship all 7 unchanged. Prefix set clean against 504 headers. Unanimous.
