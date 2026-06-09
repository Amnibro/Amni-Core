---
tier: v1.0.48
theme: Chaos Engineering Tools
date: 2026-04-19
---

# Guardian Council v1.0.48 — Chaos Engineering Tools

## Slate (Pathfinder nomination carried forward from v1.0.47)

chaos_monkey_gw, gremlin_gw, litmus_gw, chaos_mesh_gw, pumba_gw, toxiproxy_gw, powerfulseal_gw

## Prefixes (collision-checked)

- chaos_monkey_gw → `cmyg` (pivoted from `cmkg` which collided with cmake_gw)
- gremlin_gw → `grmg`
- litmus_gw → `ltmg`
- chaos_mesh_gw → `cmhg`
- pumba_gw → `pmbg`
- toxiproxy_gw → `tpxg`
- powerfulseal_gw → `pwsg`

1 prefix pivot (`cmkg` → `cmyg`, dodging cmake_gw). All others clean.

## Sentinel shapes (5 cap/bitmap + 2 equality-pin = +33)

- chaos_monkey_gw (cmyg): termination_rate_cap — rejected_terminations
- gremlin_gw (grmg): attack_type_mask — rejected_attack (bitmap)
- litmus_gw (ltmg): experiment_pin — rejected_experiment (EQ)
- chaos_mesh_gw (cmhg): fault_count_cap — rejected_faults
- pumba_gw (pmbg): container_count_cap — rejected_containers
- toxiproxy_gw (tpxg): toxic_mask — rejected_toxic (bitmap)
- powerfulseal_gw (pwsg): pod_kill_pin — rejected_kill (EQ)

## Guardians

- **Architect**: Chaos engineering has clean mapping — rates & counts as caps, attack/toxic bitmaps, experiment/kill pins. Approve slate.
- **Sentinel**: Split is 5 cap/bitmap + 2 EQ = canonical +33. Approve.
- **Scholar**: `cmkg` had to pivot; cmake_gw sits in the `cmk*` namespace. `cmyg` is distinct, `cmhg` for chaos_mesh is also distinct. Approve.
- **Engineer**: Struct/init/op pattern matches prior 47 tiers. Approve.
- **Pathfinder**: Next tier v1.0.49 should be **Service Discovery Tools** (eureka_gw, consul_sd_gw, zookeeper_sd_gw, etcd_sd_gw, nacos_gw, dnssd_gw, serf_gw).

Majority: 5/5 approve. Proceed.
