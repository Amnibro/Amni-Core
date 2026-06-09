---
tier: v1.0.47
theme: Load Testing Tools
date: 2026-04-19
---

# Guardian Council v1.0.47 — Load Testing Tools

## Slate (Pathfinder nomination carried forward from v1.0.46)

locust_gw, k6_gw, gatling_gw, jmeter_gw, artillery_gw, vegeta_gw, tsung_gw

## Prefixes (collision-checked)

- locust_gw → `lcug`
- k6_gw → `k6xg`
- gatling_gw → `gtlg`
- jmeter_gw → `jmtg`
- artillery_gw → `arlg`
- vegeta_gw → `vgtg`
- tsung_gw → `tsng`

Zero collisions on filename or 4-letter prefix axes.

## Sentinel shapes (5 cap/bitmap + 2 equality-pin = +33)

- locust_gw (lcug): user_count_cap — rejected_users
- k6_gw (k6xg): vus_count_cap — rejected_vus
- gatling_gw (gtlg): scenario_pin — rejected_scenario (EQ)
- jmeter_gw (jmtg): thread_group_mask — rejected_group (bitmap)
- artillery_gw (arlg): arrival_rate_cap — rejected_arrivals
- vegeta_gw (vgtg): request_rate_cap — rejected_rate
- tsung_gw (tsng): load_phase_pin — rejected_phase (EQ)

## Guardians

- **Architect**: Load testing tools gate around count/rate caps and scenario/phase pins — clean mapping to established shapes. Approve.
- **Sentinel**: 5 cap/bitmap + 2 EQ = canonical +33 split. Approve.
- **Scholar**: k6_gw uses `k6xg` to produce a valid 4-char C identifier prefix (can't start with digit in middle either; here digit is fine since it's not leading). Approve.
- **Engineer**: Struct/init/op pattern identical to prior 46 tiers. Approve.
- **Pathfinder**: Next tier v1.0.48 should be **Chaos Engineering Tools** (chaos_monkey_gw, gremlin_gw, litmus_gw, chaos_mesh_gw, pumba_gw, toxiproxy_gw, powerfulseal_gw).

Majority: 5/5 approve. Proceed.
