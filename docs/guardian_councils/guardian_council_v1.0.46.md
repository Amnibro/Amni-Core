---
tier: v1.0.46
theme: Benchmarking Tools
date: 2026-04-19
---

# Guardian Council v1.0.46 — Benchmarking Tools

## Slate (Pathfinder nomination carried forward from v1.0.45)

pytest_benchmark_gw, asv_gw, jmh_gw, criterion_gw, hyperfine_gw, sysbench_gw, wrk_gw

## Prefixes (collision-checked)

- pytest_benchmark_gw → `ptbg` (distinct from pytest_gw `pytg`)
- asv_gw → `asvg`
- jmh_gw → `jmhg`
- criterion_gw → `crtg`
- hyperfine_gw → `hpfg`
- sysbench_gw → `ssbg`
- wrk_gw → `wrkg`

Zero collisions on filename or 4-letter prefix axes.

## Sentinel shapes (5 cap/bitmap + 2 equality-pin = +33)

- pytest_benchmark_gw (ptbg): iteration_count_cap — rejected_iterations
- asv_gw (asvg): commit_pin — rejected_commit (EQ)
- jmh_gw (jmhg): warmup_count_cap — rejected_warmup
- criterion_gw (crtg): sample_size_cap — rejected_sample
- hyperfine_gw (hpfg): run_count_cap — rejected_runs
- sysbench_gw (ssbg): thread_mask — rejected_thread (bitmap)
- wrk_gw (wrkg): connection_pin — rejected_connection (EQ)

## Guardians

- **Architect**: Benchmarking tools naturally split by run-count gating (cap) vs pinned reference commit/connection (EQ). Approve slate.
- **Sentinel**: All 7 shapes match established templates; rejection counter names follow typed convention. Approve.
- **Scholar**: pytest_benchmark is pytest-plugin sibling — distinct prefix `ptbg` avoids the `pytg` pytest_gw namespace. Approve.
- **Engineer**: Fixed-size struct, zero heap, ternary gate body — consistent with all prior tiers. Approve.
- **Pathfinder**: Next tier v1.0.47 should be **Load Testing Tools** (locust_gw, k6_gw, gatling_gw, jmeter_gw, artillery_gw, vegeta_gw, tsung_gw).

Majority: 5/5 approve. Proceed.
