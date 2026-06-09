# Guardian Council — v0.66.0 Eval/Bench Tier

**Candidates**: ragas, trulens, deepeval, promptfoo, langsmith_eval, giskard, inspect_ai
**Pre-check**: 0 filename collisions. Prefix collisions: `amni_rg_` owned by rasgo → use `amni_rgs_`; `amni_tls_` owned by tls → use `amni_trl_`. Final prefix set: rgs/trl/dve/pfo/lse/gsk/iai. All clean against 490 headers.

## Architect
Eval systems all converge on one shape: score-against-threshold. Pick the threshold axis per module. ragas=metric_score≤max, deepeval=pass_ratio≥min, giskard=class_bitmap. Identity/ordering modules: trulens=binding lookup, langsmith_eval=monotonic run_id, inspect_ai=unique sample_id. DAG gate: promptfoo=row.completed gate.

## Sentinel
Reject on threshold crossing. ragas rejected_score_exceeded when score>max; deepeval rejected_ratio_below when pct<min_ratio; giskard rejected_class_denied; trulens rejected_feedback_unbound; langsmith_eval rejected_run_id_regress; inspect_ai rejected_sample_id_dup; promptfoo rejected_row_pending. Every reject increments typed counter.

## Scholar
Real-world anchors: Ragas evaluates RAG pipelines on faithfulness/answer_relevancy; TruLens binds feedback functions to trace records; DeepEval is pytest-style assertions on LLM outputs; PromptFoo runs a YAML test matrix; LangSmith Eval numbers runs sequentially; Giskard flags toxicity/bias/leakage classes; Inspect AI (UK AISI) requires unique sample IDs per eval set. Gates picked to isolate each tool's load-bearing invariant.

## Engineer
Keep integer-ratio pattern for deepeval: store `(pass_count*100) >= (total*min_ratio_pct)` to avoid floats. Bitmap for giskard = single u32 (simple). Hash table not needed — linear scan fine at 16 or 32 slots.

## Pathfinder
After Eval/Bench, Safety/Guardrails next: nemo_guardrails, guardrails_ai, llamaguard_gw, presidio, lmguard, rebuff, promptinject_gw. Then Observability for LLMs (langfuse, helicone, phoenix, lunary, literal_ai, openllmetry, datadog_llm).

## Decision
Ship 7 unchanged: ragas, trulens, deepeval, promptfoo, langsmith_eval, giskard, inspect_ai. Prefixes pivoted. Unanimous.
