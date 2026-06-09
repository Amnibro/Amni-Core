# Guardian Council v1.0.53 — Search Engines

## Tier
elasticsearch_gw, solr_gw, opensearch_gw, meilisearch_gw, typesense_gw, zinc_gw, vespa_gw

## Pre-check Collisions
- Non-gw elasticsearch.h / solr.h / opensearch.h / meilisearch.h / typesense.h / vespa.h exist but don't conflict with `<name>_gw.h`
- Prefixes verified free: esrg, solg, opsr, mlsg, tpsg, zncg, vspg
- opensearch uses `opsr` (not `opsg` — already taken by opentsdb_gw in v1.0.52)

## Guardian Proposals
- **Architect**: Keep Search Engines tier intact — no pivots needed since non-gw filenames don't conflict.
- **Sentinel**: 5 cap/bitmap + 2 EQ shape for +33 per tick. Counters: rejected_shard/core/index/document/collection/field/tenant.
- **Scholar**: Search engines map cleanly to capacity gates (shards, documents, tenants) and allowlists (indices, collections). Pinning fits solr core and zinc field semantics.
- **Engineer**: Standard amni_<prefix>_t struct + init + single verb fn. No heap. Fixed-size. Zero comments.
- **Pathfinder**: Next tier v1.0.54 should be **Full-Text Search Libs** (tantivy_gw, lucene_gw, bleve_gw, whoosh_gw, xapian_gw, sphinx_gw, manticore_gw).

## Vote
All 5 aligned. Proceed.

## Final Sentinel Plan
- elasticsearch_gw (esrg): shard_count_cap — rejected_shard — `index(shards)` — cap
- solr_gw (solg): core_pin — rejected_core — `update(core)` — EQ
- opensearch_gw (opsr): index_mask — rejected_index — `search(index)` — bitmap
- meilisearch_gw (mlsg): document_count_cap — rejected_document — `add(documents)` — cap
- typesense_gw (tpsg): collection_mask — rejected_collection — `index(collection)` — bitmap
- zinc_gw (zncg): field_pin — rejected_field — `match(field)` — EQ
- vespa_gw (vspg): tenant_count_cap — rejected_tenant — `deploy(tenants)` — cap
