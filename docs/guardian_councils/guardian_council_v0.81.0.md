# Guardian Council — v0.81.0 Continuous Delivery

**Architect**: 7 CD platforms, each .h/.c pair, fixed state, no heap. `_gw` not appended (base names unowned). Confirmed.

**Sentinel**: Per-module typed `rejected_*` counters:
- argo_cd (amni_acg_): app sync wave cap → rejected_sync_wave
- flux_cd (amni_fcg_): kustomization depth cap → rejected_kustomize_depth
- spinnaker (amni_spg_): pipeline stage cap → rejected_stage_cap
- harness (amni_hsg_): deployment step cap → rejected_step_cap (prefix amni_hng_ owned by hnswlib → pivoted to amni_hsg_)
- octopus (amni_ocg_): release channel cap → rejected_channel_cap
- codefresh (amni_cfg_): step concurrency cap → rejected_concurrency_cap
- jenkins_x (amni_jxg_): promotion environment cap → rejected_promo_env_cap

**Scholar**: Mirrors orchestrator tier; CD tooling is sync-wave/stage/promotion semantics — well-known patterns.

**Engineer**: Pre-check 595 headers — 0 filename collisions, 1 prefix collision resolved (hng → hsg). Wire-up identical to v0.80.0 pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.82.0 GitOps Toolkits (jsonnet_gw, kpt_gw, kustomize_gw, helmfile_gw, tanka_gw, cdk8s_gw, pulumi_gw).

**Vote**: 5/5 approve. Ship.
