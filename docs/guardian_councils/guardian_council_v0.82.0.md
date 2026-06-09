# Guardian Council — v0.82.0 GitOps Toolkits

**Architect**: 7 toolkit gateways with `_gw` suffix; fixed state, no heap.

**Sentinel**: Per-module typed `rejected_*` counters:
- jsonnet_gw (amni_jsg_): import-chain depth cap → rejected_import_depth (prefix amni_jng_ owned by janusgraph → pivoted to amni_jsg_)
- kpt_gw (amni_kpg_): function pipeline length cap → rejected_pipeline_len
- kustomize_gw (amni_kzg_): overlay depth cap → rejected_overlay_depth
- helmfile_gw (amni_hfg_): release count cap → rejected_release_cap
- tanka_gw (amni_tng_): environment cap → rejected_env_cap
- cdk8s_gw (amni_cdg_): construct tree depth cap → rejected_tree_depth
- pulumi_gw (amni_pug_): resource graph node cap → rejected_node_cap

**Scholar**: GitOps toolkits all share import/overlay/composition tree shape — depth/cap gates suffice.

**Engineer**: 602 headers, 0 filename collisions, 1 prefix collision (jng) resolved. Wire-up identical pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.83.0 Secrets Managers (vault_gw, sops_gw, sealed_secrets, external_secrets, doppler_gw, akeyless_gw, conjur_gw).

**Vote**: 5/5 approve. Ship.
