# Guardian Council — v0.87.0 Log Aggregators

**Architect**: 7 log-shipper/aggregator gateways, all `_gw` suffix (loki/fluentbit base names owned). Fixed state, no heap.

**Sentinel**: Per-module typed `rejected_*` counters:
- loki_gw (amni_lokg_): label cardinality cap → rejected_label_cardinality (prefix amni_lkg_ owned by linkerd_gw → pivoted to amni_lokg_)
- fluentd_gw (amni_fdg_): plugin chain cap → rejected_plugin_chain
- fluentbit_gw (amni_fbg_): output match length cap → rejected_match_len
- vector_log_gw (amni_vlog_): transform DAG depth cap → rejected_dag_depth
- logstash_gw (amni_lstg_): pipeline worker cap → rejected_worker_cap
- splunk_gw (amni_splg_): HEC batch byte cap → rejected_hec_bytes
- graylog_gw (amni_gylg_): stream rule cap → rejected_stream_rule

**Scholar**: Log aggregators all share input→filter→output topology with cardinality/depth/cap gates. Standard.

**Engineer**: 637 headers; 2 base filename collisions resolved via `_gw`, 1 prefix collision (lkg → lokg). Wire-up identical pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.88.0 Notification Channels (slack_gw, pagerduty_gw, opsgenie_gw, victorops_gw, msteams_gw, discord_gw, mattermost_gw).

**Vote**: 5/5 approve. Ship.
