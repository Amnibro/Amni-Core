# Guardian Council v1.0.52 — Time-Series Databases

## Tier
timescaledb_gw, questdb_gw, kdb_gw, tdengine_gw, druid_gw, opentsdb_gw, siridb_gw

## Pre-check Collisions
- influxdb_gw / victoriametrics_gw / m3db_gw ALREADY SHIPPED — pivoted out
- Replacements: opentsdb_gw, siridb_gw (druid_gw already in plan absorbs m3db slot)
- Prefixes verified free: tsdg, qdbg, kdbg, tdng, drdg, opsg, srdg

## Guardian Proposals
- **Architect**: Keep Time-Series Databases tier intact, pivot collided members to equivalent TSDBs (OpenTSDB, SiriDB) — preserves semantic coherence of tier.
- **Sentinel**: 5 cap/bitmap + 2 EQ shape matches prior tiers for consistent +33 per tick. Counters: rejected_hypertable/partition/column/stable/segment/metric/series.
- **Scholar**: TSDB modules map naturally to capacity gates (metrics/segments/series) and pinning (hypertable ID, column query). Bitmap suits partition/stable allowlists.
- **Engineer**: Use standard amni_<prefix>_t struct + init + single verb fn. No heap. Fixed-size. Zero comments.
- **Pathfinder**: Next tier v1.0.53 should be **Search Engines** (elasticsearch_gw, solr_gw, opensearch_gw, meilisearch_gw, typesense_gw, zinc_gw, vespa_gw).

## Vote
All 5 aligned. Proceed.

## Final Sentinel Plan
- timescaledb_gw (tsdg): hypertable_pin — rejected_hypertable — `chunk(hypertable)` — EQ
- questdb_gw (qdbg): partition_mask — rejected_partition — `ingest(partition)` — bitmap
- kdb_gw (kdbg): column_pin — rejected_column — `query(column)` — EQ
- tdengine_gw (tdng): stable_mask — rejected_stable — `subscribe(stable)` — bitmap
- druid_gw (drdg): segment_count_cap — rejected_segment — `aggregate(segments)` — cap
- opentsdb_gw (opsg): metric_count_cap — rejected_metric — `write(metrics)` — cap
- siridb_gw (srdg): series_count_cap — rejected_series — `insert(series)` — cap
