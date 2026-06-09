# Guardian Council — v0.84.0 Policy Engines

**Architect**: 7 policy engine gateways with `_gw` suffix; fixed state, no heap.

**Sentinel**: Per-module typed `rejected_*` counters:
- opa_gw (amni_opg_): rego module count cap → rejected_module_cap
- kyverno_gw (amni_kvg_): policy rule count cap → rejected_rule_cap
- gatekeeper_gw (amni_gkg_): constraint template cap → rejected_template_cap
- falco_gw (amni_flcg_): event severity bitmap allowlist → rejected_severity_blocked
- kubescape_gw (amni_kspg_): control framework cap → rejected_framework_cap (prefix amni_ksg_ owned by kafka_streams_gw → pivoted to amni_kspg_)
- polaris_gw (amni_plrg_): check category cap → rejected_category_cap (prefix amni_plg_ owned by pulsar_gw → pivoted to amni_plrg_)
- sentinel_gw (amni_sntg_): policy import depth cap → rejected_import_depth (prefix amni_sng_ owned by singer → pivoted to amni_sntg_)

**Scholar**: Policy engines share rule/constraint cap shape; falco uses bitmap-allowlist (already validated pattern from linkerd/gvisor).

**Engineer**: 616 headers; 0 filename collisions, 3 prefix collisions resolved. Wire-up identical pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.85.0 Observability Tracing (jaeger_gw, zipkin_gw, tempo_gw, otel_collector, signoz_gw, lightstep_gw, honeycomb_gw).

**Vote**: 5/5 approve. Ship.
