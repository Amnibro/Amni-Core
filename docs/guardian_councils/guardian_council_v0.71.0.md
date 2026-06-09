# Guardian Council — v0.71.0 Reranker Gateways Tier

**Candidates**: cohere_rerank, voyage_rerank, jina_rerank, mxbai_rerank, rank_bm25_gw, ms_marco_rerank, flashrank
**Pre-check**: 0 filename + 0 prefix collisions against 525 headers. Prefix set: cor/vor/jnr/mxr/rbm/msm/flr. Note bge_rerank stays at amni_bge_; cohere_embed stays at amni_coh_. Distinct from both.

## Architect
Rerank invariants: score floor, doc count cap, query length cap, parameter bounds, latency budget. Each gate blocks one pathology downstream retrievers can introduce. Keep constant-time scan where possible.

## Sentinel
cor rejected_model_version, vor rejected_doc_cap, jnr rejected_score_below, mxr rejected_query_length, rbm rejected_k1_out_of_range, msm rejected_pair_batch_cap, flr rejected_budget_exceeded.

## Scholar
Cohere Rerank has discrete model versions (rerank-v3.5, multilingual-v3.0); Voyage Rerank supports up to 1000 docs per call; Jina Reranker v2 returns relevance scores 0..1; mxbai-rerank-large has query length limits; BM25 uses k1 (typically 1.2–2.0), bounded; MS MARCO cross-encoders rerank batches of pairs; FlashRank targets low-latency CPU rerank with budget.

## Engineer
BM25 k1 as fixed-point ×100 (k1_x100); accept when k1_x100 in [0, 300]. FlashRank: observed_ms ≤ budget_ms. Cohere version: exact match against allowed u32.

## Pathfinder
After Reranker Gateways, Document Loaders tier (pypdf_gw, pdfminer_gw, docx_gw, epub_gw, csv_gw, html_gw, rtf_gw), then Chunking Strategies (recursive_char, semantic_chunker, markdown_chunker, code_chunker, html_chunker, latex_chunker, sentence_chunker).

## Decision
Ship 7 unchanged. Unanimous.
