# Guardian Council — v0.48.0 "Embed"
Date: 2026-04-19
Tier: Embedding / tokenizer encoder layer feeding Vector.
Modules (7): sentence_transformers, openai_embed, cohere_embed, sbert_pool, bge_rerank, tiktoken, sentencepiece

## Architect
BUILD. Each daemon = single .h/.c. Local encoders (sentence_transformers, sbert_pool, bge_rerank), API-bound encoders (openai, cohere) with rate budgets, tokenizers (tiktoken, sentencepiece). Tier slots cleanly below Vector (text → vec → store).

## Sentinel
BUILD. Seven distinct rejection-counter flavors:
- sentence_transformers: rejected_model_unknown (model registry gate)
- openai_embed: rejected_rate_limit (req-budget debit)
- cohere_embed: rejected_truncate (max_tokens cap)
- sbert_pool: rejected_invalid_strategy (mean/cls/max enum gate)
- bge_rerank: rejected_below_threshold (score floor)
- tiktoken: rejected_unknown_token (vocab range check)
- sentencepiece: rejected_oov (piece-id bounds)

## Scholar
BUILD. Names align with industry canon — sentence-transformers, OpenAI embeddings, Cohere embed, SBERT pooling, BGE rerankers, tiktoken (cl100k), SentencePiece (BPE/Unigram). Faithful core mechanics each.

## Engineer
BUILD. Memory caps: sentence_transformers 8 models × 32 cached embeds, openai_embed budget=100/window × 32 reqs, cohere_embed 32 reqs × max_tokens=512, sbert_pool 4 strategies, bge_rerank 32 pairs × threshold, tiktoken vocab=256 × 32 tokens, sentencepiece vocab=256 × 32 pieces. ~5KB.

## Pathfinder
BUILD. Projection: 4398 → ~4470 passes / 0 fails. Per-module: st 9, openai 9, cohere 8, sbert 9, bge 9, tiktoken 11, sp 11 = ~66 new T() assertions.

## Verdict: 5-0 BUILD
