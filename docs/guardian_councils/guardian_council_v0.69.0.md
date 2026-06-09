# Guardian Council — v0.69.0 RAG Infra Tier

**Candidates**: unstructured, llmwhisperer, marker, layoutparser, colbert_retrieval, splade_index, pyserini
**Pre-check**: 0 filename + 0 prefix collisions against 511 headers. Prefix set: uns/lwh/mrk/lpr/cbt/spl/psr.

## Architect
RAG infra is ingestion → indexing → retrieval. Pick the invariant that breaks the pipeline. Element type enum (unstructured), OCR confidence floor (llmwhisperer), content hash pin (marker), geometric bounds (layoutparser), retrieval k cap (colbert), sparsity cap (splade), query complexity cap (pyserini).

## Sentinel
Name the failure precisely. uns rejected_element_kind_invalid, lwh rejected_low_confidence, mrk rejected_doc_hash, lpr rejected_bbox_out_of_bounds, cbt rejected_topk_exceeded, spl rejected_nnz_exceeded, psr rejected_token_count_exceeded.

## Scholar
Unstructured.io normalizes docs into Title/NarrativeText/ListItem/Table/Image elements; LLMWhisperer reports OCR confidence scores per page; Marker converts PDF to markdown with content-addressable output; LayoutParser returns bboxes that must fit page dimensions; ColBERT retrieval is late-interaction top-k; SPLADE learned sparse vectors have bounded non-zero counts; Pyserini wraps Lucene BM25 with query token caps. Each gate is the one that would corrupt downstream retrieval.

## Engineer
Layout bbox: check `x+w <= page_w && y+h <= page_h` with unsigned arithmetic care (no underflow since inputs are uint). Splade: iterate indices array, count non-zeros against cap. Keep all structures fixed-size 16 or 32.

## Pathfinder
After RAG Infra, Embedding Gateways (sentence_transformers_gw, instructor_embeddings, cohere_embed, voyage_embed, nomic_embed, jina_embed, mistral_embed), then Reranker Gateways (cohere_rerank, voyage_rerank, jina_rerank, bge_rerank, mxbai_rerank, rank_bm25_gw, ms_marco_rerank).

## Decision
Ship all 7. Unanimous.
