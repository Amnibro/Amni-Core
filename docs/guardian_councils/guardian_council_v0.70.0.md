# Guardian Council — v0.70.0 Embedding Gateways Tier [milestone]

**Candidates**: sentence_transformers_gw, instructor_embeddings, cohere_embed, voyage_embed, nomic_embed, jina_embed, mistral_embed
**Pre-check**: 3 filename collisions (sentence_transformers.h, instructor.h, cohere_embed.h all already owned); bge prefix also collides (bge_rerank owns amni_bge_). Pivot swap 3 candidates → bge_embed/e5_embed/gte_embed, using amni_bgee_/e5e_/gte_. Final set: voyage_embed, nomic_embed, jina_embed, mistral_embed, bge_embed, e5_embed, gte_embed. All prefixes clean against 518 headers.

## Architect
Each embedding gateway has one load-bearing invariant. Dimension match (vector must be right dim), batch-size cap, token-count cap, normalization check. Pick a distinct axis per module so they compose.

## Sentinel
Typed counters per failure: rejected_dim_mismatch (voyage, e5), rejected_batch_cap (nomic), rejected_token_cap (jina, gte), rejected_modality_mismatch (mistral enum), rejected_not_normalized (bge-embed L2-norm integer approximation).

## Scholar
Voyage AI exposes voyage-3, voyage-3-large at fixed dims (1024/1536); Nomic embed-text-v1.5 supports variable output dims via Matryoshka; Jina v3 handles long documents with token cap; Mistral embed has text/code modality flag; BGE embeddings require L2-normalization; E5 has instruction/passage/query role; GTE has multi-stage reranking aware embedding. One invariant per — keeps Sentinel simple.

## Engineer
For bge normalized: pass `norm_sq_x1e6` (integer L2-norm squared ×1e6); accept if within tolerance of 1e6 (±5000). Fixed-point avoids floats. Mistral modality: enum TEXT=1/CODE=2. E5 role: QUERY=1/PASSAGE=2/INSTRUCTION=3.

## Pathfinder
After Embedding gateways, Reranker gateways (cohere_rerank, voyage_rerank, jina_rerank, mxbai_rerank, rank_bm25_gw, ms_marco_rerank, flashrank), then Document Loaders (pypdf_gw, pdfminer_gw, docx_gw, epub_gw, csv_gw, html_gw, rtf_gw).

## Decision
Ship 7 with 3-module pivot: voyage_embed (amni_voy_), nomic_embed (amni_nmc_), jina_embed (amni_jna_), mistral_embed (amni_mste_), bge_embed (amni_bgee_), e5_embed (amni_e5e_), gte_embed (amni_gte_). Unanimous.
