# Guardian Council — v0.86.0 Metrics Stacks

**Architect**: 7 metrics-store gateways, all `_gw` suffix (3 base names owned: prometheus, mimir, influxdb). Fixed state, no heap.

**Sentinel**: Per-module typed `rejected_*` counters:
- prometheus_gw (amni_prmg_): scrape interval ms range gate → rejected_scrape_interval (prefix amni_pmg_ owned by podman_gw → pivoted to amni_prmg_)
- victoriametrics_gw (amni_vmg_): tsdb shard cap → rejected_shard_cap
- thanos_gw (amni_thg_): query store gateway cap → rejected_store_gw_cap
- mimir_gw (amni_mmg_): tenant cap → rejected_tenant_cap
- influxdb_gw (amni_ifg_): bucket cap → rejected_bucket_cap
- m3db_gw (amni_m3g_): namespace cap → rejected_namespace_cap
- datadog_gw (amni_ddg_): agent flush interval ms range → rejected_flush_interval

**Scholar**: Metrics stacks share scrape/shard/tenant/bucket primitives. Range gates and caps cover them.

**Engineer**: 630 headers; 3 base filename collisions resolved via `_gw`, 1 prefix collision (pmg → prmg). Wire-up identical pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.87.0 Log Aggregators (loki_gw, fluentd_gw, fluentbit_gw, vector_log_gw, logstash_gw, splunk_gw, graylog_gw).

**Vote**: 5/5 approve. Ship.
