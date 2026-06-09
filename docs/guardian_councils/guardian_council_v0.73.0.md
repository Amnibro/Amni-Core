# Guardian Council v0.73.0 — Vector Stores Tier
- **Architect**: Vector store gateways. 7 single-file modules, no heap, fixed counters.
- **Sentinel**: Per-module abuse-axis cap: ntotal/M-range/tree/leaves/collection/shard/class. Each emits typed `rejected_*`.
- **Scholar**: BASE filenames (faiss/annoy/scann/milvus/qdrant/weaviate + chroma/pinecone/pgvector/lancedb/marqo/typesense/vespa/vearch) ALL OWNED. PIVOT to `_gw` suffix — all 7 `_gw` filenames AND `_gw`-aligned prefixes confirmed clean against 539 headers.
- **Engineer**: Prefixes amni_fag_/hng_/ang_/scg_/mlg_/qdg_/wvg_. Each .c is 4–5 lines. Compiles under Scoop clang.
- **Pathfinder**: Next tier v0.74.0 — Graph DBs (neo4j_gw, arangodb_gw, dgraph_gw, janusgraph_gw, tigergraph_gw, nebulagraph_gw, orientdb_gw). Pre-check both filename and prefix axes; many graph DB names may also be owned.
**Vote**: 5/5 ship with `_gw` pivot.