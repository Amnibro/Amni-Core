# Guardian Council — v0.85.0 Observability Tracing

**Architect**: 7 tracing backends, all `_gw` suffix (4 base names owned: jaeger, zipkin, tempo, otel_collector). Fixed state, no heap.

**Sentinel**: Per-module typed `rejected_*` counters:
- jaeger_gw (amni_jgg_): span batch size cap → rejected_batch_cap
- zipkin_gw (amni_zpg_): trace ID hex length pin (32 chars) → rejected_traceid_len
- tempo_gw (amni_tpg_): block retention day cap → rejected_retention_days
- otel_collector_gw (amni_otc_): receiver pipeline cap → rejected_pipeline_cap
- signoz_gw (amni_sgz_): query window seconds range → rejected_query_window
- lightstep_gw (amni_lsg_): satellite cap → rejected_satellite_cap
- honeycomb_gw (amni_hcg_): event payload byte cap → rejected_payload_bytes

**Scholar**: Tracing systems share span/trace/event semantics; gates fall into batch/length/window/cap families.

**Engineer**: 623 headers; 0 prefix collisions, 4 base filename collisions resolved via `_gw`. Wire-up identical pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.86.0 Metrics Stacks (prometheus_gw, victoriametrics_gw, thanos_gw, mimir_gw, influxdb_gw, m3db_gw, datadog_gw).

**Vote**: 5/5 approve. Ship.
