# Guardian Council — v0.56.0 "Search"
**Date:** 2026-04-19
**Tier:** Search (elasticsearch_mapping, opensearch, solr, meilisearch, typesense, tantivy, sonic)
**Baseline:** 4852 passes / 0 failures (v0.55.0 "DB")
**Headers pre-tick:** 420

## Motion
BUILD 7 search-engine modules.

## Pre-check
- `elasticsearch.h` pre-exists (`amni_es_*`, add/search) — ship `elasticsearch_mapping.h` with `amni_esm_*` for the field-mapping axis.
- opensearch (`amni_os_*`), solr (`amni_sr_*`), meilisearch (`amni_ms_*`), typesense (`amni_ts_*`), tantivy (`amni_tv_*`), sonic (`amni_sn_*`): all new. 0 real collisions.

## Guardians
- **Architect:** BUILD. DB was the system of record; Search is *the layer that makes records findable*. Field mapping type (esm), version compat (os), schema field type (sr), typo/synonym budget (ms), facet cardinality (ts), segment merge ordering (tv), ring-buffer overflow (sn). Each module captures the knob its product is known for.
- **Sentinel:** BUILD. Rejection axes: rejected_type_mismatch (esm), rejected_version_incompat (os), rejected_field_type (sr), rejected_typo_budget_exceeded (ms), rejected_facet_overflow (ts), rejected_segment_out_of_order (tv), rejected_ring_overflow (sn).
- **Scholar:** BUILD. Lucene segment merge requires monotonic segment IDs. Meilisearch limits typo budget per query (real knob). Sonic's fixed ring buffer is the actual storage model — oldest entries fall off.
- **Engineer:** BUILD. Projection: **4911 ±15** (+59).
- **Pathfinder:** BUILD. Future tiers: Object (minio, s3_gw, rados, garage, seaweedfs, juicefs, gcs_gw), Graph (neo4j, dgraph, janusgraph, arangodb, tigergraph, nebula, terminusdb), Timeseries (influxdb, timescale, prometheus_tsdb, victoria_metrics, questdb, kdb, m3).

## Vote
**5-0 BUILD.** Projection 4911 passes / 0 fails.
