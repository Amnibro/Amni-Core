# Guardian Council — v0.80.0 API Gateways

**Architect**: Each gateway gets its own .h/.c pair under `_gw` suffix discipline. 7 modules, ~5 LOC each, fixed-size state, no heap. Confirmed.

**Sentinel**: Per-module typed `rejected_*` counters with explicit gates:
- kong_gw (amni_kgg_): plugin chain depth cap → rejected_plugin_depth
- tyk_gw (amni_tkg_): API definition cap → rejected_api_def_cap
- apigee_gw (amni_apg_): quota window window-int integer-ratio gate → rejected_quota_exceeded
- krakend_gw (amni_krg_): backend fan-out cap → rejected_backend_fanout
- gloo_gw (amni_glg_): upstream cap → rejected_upstream_cap
- ambassador_gw (amni_amg_): mapping cap → rejected_mapping_cap
- zuul_gw (amni_zlg_): filter chain depth cap → rejected_filter_depth

**Scholar**: API gateway tier mirrors service mesh ingress/egress patterns; quota gate (apigee) leverages already-validated integer-ratio idiom from PTEX. No new techniques.

**Engineer**: Pre-check confirms 0/0/0 collisions across 588 headers (filename, _gw, prefix). Wire-up identical to v0.79.0 pattern. Expected pass delta: +34 (5655 → 5689).

**Pathfinder**: Next tier candidates — v0.81.0 Workflow CD (argo_cd, flux_cd, spinnaker, harness, octopus, codefresh, jenkins_x).

**Vote**: 5/5 approve. Ship.
