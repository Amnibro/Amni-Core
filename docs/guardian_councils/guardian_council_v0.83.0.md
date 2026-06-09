# Guardian Council — v0.83.0 Secrets Managers

**Architect**: 7 secrets managers, fixed state, no heap. vault.h owned (uses amni_vault_ prefix) — vault_gw filename free; non-collision with amni_vlg_.

**Sentinel**: Per-module typed `rejected_*` counters:
- vault_gw (amni_vlg_): TTL-window lease check → rejected_lease_expired
- sops_gw (amni_spsg_): KMS keyring cap → rejected_keyring_cap
- sealed_secrets (amni_ssg_): namespace cap → rejected_ns_cap
- external_secrets (amni_esg_): refresh interval ms range gate → rejected_refresh_interval
- doppler_gw (amni_dpg_): config name length cap → rejected_name_len
- akeyless_gw (amni_akg_): role binding cap → rejected_role_cap
- conjur_gw (amni_cjg_): policy depth cap → rejected_policy_depth

**Scholar**: Secrets management gates fall into TTL/KMS/RBAC families — well-known patterns.

**Engineer**: Pre-check 609 headers — 0 prefix collisions, 1 base filename (vault) but vault_gw is free. Wire-up identical pattern. Expected delta +35.

**Pathfinder**: Next tier candidates — v0.84.0 Policy Engines (opa_gw, kyverno_gw, gatekeeper_gw, falco_gw, kubescape_gw, polaris_gw, sentinel_gw).

**Vote**: 5/5 approve. Ship.
