# Guardian Council v1.0.54 — Full-Text Search Libs

## Tier
tantivy_gw, lucene_gw, bleve_gw, whoosh_gw, xapian_gw, sphinx_gw, manticore_gw

## Pre-check Collisions
- Non-gw tantivy.h exists, no _gw conflict
- 1 prefix pivot: sphinx_gw sphg→spxg (sphg taken by siphash_gw v1.0.28)
- Final prefixes: tntg, lucg, blvg, whog, xpng, spxg, mntg

## Guardian Proposals
- **Architect**: Keep tier intact, pivot sphinx prefix only.
- **Sentinel**: 5 cap/bitmap + 2 EQ shape for +33. Counters: rejected_segment/term/field/writer/database/index/replica.
- **Scholar**: Full-text libs fit capacity gates (segments/writers/replicas) + allowlists (fields/indices) + pinning (term query, database handle).
- **Engineer**: Standard struct + init + verb fn. No heap. Zero comments.
- **Pathfinder**: Next tier v1.0.55 should be **ML Frameworks** (pytorch_gw, tensorflow_gw, jax_gw, mxnet_gw, chainer_gw, paddle_gw, mindspore_gw).

## Vote
All 5 aligned. Proceed.

## Final Sentinel Plan
- tantivy_gw (tntg): segment_count_cap — rejected_segment — `commit(segments)` — cap
- lucene_gw (lucg): term_pin — rejected_term — `query(term)` — EQ
- bleve_gw (blvg): field_mask — rejected_field — `index(field)` — bitmap
- whoosh_gw (whog): writer_count_cap — rejected_writer — `flush(writers)` — cap
- xapian_gw (xpng): database_pin — rejected_database — `open(database)` — EQ
- sphinx_gw (spxg): index_mask — rejected_index — `search(index)` — bitmap
- manticore_gw (mntg): replica_count_cap — rejected_replica — `distribute(replicas)` — cap
