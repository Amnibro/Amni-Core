# Guardian Council — v0.47.0 "Vector"
Date: 2026-04-19
Tier: Vector DB / RAG retrieval layer feeding Serve.
Modules (7): qdrant, milvus, weaviate, chroma, pgvector, faiss_index, lancedb

## Architect
BUILD. Each engine = single .h/.c with bounded vector arrays + dim guards. Mirrors real-world RAG stack: dense vectors, collections/indexes, ANN search, schema validation. Tier sits naturally below Serve: retrieval → inference.

## Sentinel
BUILD. Seven distinct rejection-counter flavors:
- qdrant: rejected_dim_mismatch (collection embed_dim guard)
- milvus: rejected_no_collection (collection lookup gate)
- weaviate: rejected_class_unknown (class registry gate)
- chroma: rejected_dup_id (per-collection id uniqueness)
- pgvector: rejected_table_missing (table lookup gate)
- faiss_index: rejected_index_untrained (train-before-add gate)
- lancedb: rejected_schema_mismatch (column-count check)

## Scholar
BUILD. Names align with industry canon — Qdrant, Milvus, Weaviate, Chroma, pgvector (Postgres ext), FAISS, LanceDB. Each ships a faithful core sentinel.

## Engineer
BUILD. Memory caps: qdrant 8 collections × 32 vecs × dim=8, milvus 8 colls × 32 vecs, weaviate 8 classes × 32 objs, chroma 8 colls × 32 ids, pgvector 8 tables × 32 rows, faiss 1 index × 64 vecs × trained flag, lancedb 8 tables × 32 rows × col_count. ~6KB static.

## Pathfinder
BUILD. Projection: 4330 → ~4400 passes / 0 fails. Per-module: qdrant 10, milvus 9, weaviate 9, chroma 10, pgvector 9, faiss_index 11, lancedb 10 = ~68 new T() assertions.

## Verdict: 5-0 BUILD
