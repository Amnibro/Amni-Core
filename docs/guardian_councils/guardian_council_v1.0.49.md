---
tier: v1.0.49
theme: Service Discovery Tools
date: 2026-04-19
---

# Guardian Council v1.0.49 — Service Discovery Tools

## Slate (Pathfinder nomination carried forward from v1.0.48)

eureka_gw, consul_sd_gw, zookeeper_sd_gw, etcd_sd_gw, nacos_gw, dnssd_gw, serf_gw

## Prefixes (collision-checked)

- eureka_gw → `eurg`
- consul_sd_gw → `csdg` (distinct from consul_gw `cslg` namespace)
- zookeeper_sd_gw → `zsdg`
- etcd_sd_gw → `esdg`
- nacos_gw → `ncsg`
- dnssd_gw → `dssg`
- serf_gw → `serg`

Zero collisions. Filenames distinct from prior consul_gw, etcd, zookeeper.

## Sentinel shapes (5 cap/bitmap + 2 equality-pin = +33)

- eureka_gw (eurg): instance_count_cap — rejected_instances
- consul_sd_gw (csdg): service_mask — rejected_service (bitmap)
- zookeeper_sd_gw (zsdg): znode_pin — rejected_znode (EQ)
- etcd_sd_gw (esdg): lease_count_cap — rejected_lease
- nacos_gw (ncsg): namespace_mask — rejected_namespace (bitmap)
- dnssd_gw (dssg): record_type_cap — rejected_record
- serf_gw (serg): member_pin — rejected_member (EQ)

## Guardians

- **Architect**: Service discovery gates around instance/lease/record counts, service/namespace bitmaps, znode/member pins — canonical Sentinel shapes. Approve.
- **Sentinel**: 5 cap/bitmap + 2 EQ = +33. Approve.
- **Scholar**: consul_sd_gw vs older consul_gw (v0.79.0 service mesh) is distinct both filename and prefix. Approve.
- **Engineer**: Consistent with all prior 48 tiers. Approve.
- **Pathfinder**: Next tier v1.0.50 should be **Distributed Consensus** (raft_gw, paxos_gw, pbft_gw, hotstuff_gw, tendermint_gw, honey_badger_gw, dotted_version_gw) — milestone at v1.0.50.

Majority: 5/5 approve. Proceed.
