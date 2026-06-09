# Guardian Council — v0.37.0 "Watch"
**Date:** 2026-04-19
**Task:** Ship 7 ops/observability daemons — the control, monitoring, and secrets layer over the app/data tier.

## Candidate modules
1. **docker.c/h** — OCI image + container lifecycle daemon (distinct from `container.h` cgroup/ns layer)
2. **containerd.c/h** — low-level container runtime daemon (image pulls, task supervision)
3. **kubelet.c/h** — k8s node agent daemon (pods, status reporting)
4. **prometheus.c/h** — metrics scrape + time-series daemon (targets, series, samples)
5. **grafana.c/h** — dashboard daemon (dashboards, panels, data sources)
6. **jaeger.c/h** — distributed trace daemon (traces, spans) (distinct from `tracepoint.h` kernel tracepoint)
7. **vault.c/h** — secrets daemon (keys, seal state, leases)

## Guardians

### Architect — BUILD
Two-tier collisions resolved by naming at daemon level: docker (not container), jaeger (not tracepoint). Ops tier sits above data tier, below user desktop. Clean layering.

### Sentinel — BUILD
Typed rejection counters: docker (image-missing, name-taken), containerd (task-not-running), kubelet (pod-not-found, bad-phase), prometheus (target-down, bad-metric), grafana (panel-orphan), jaeger (span-no-trace), vault (sealed, lease-expired). First-class observability.

### Scholar — BUILD
Standard ops tier for Linux Mint servers/workstations with containerized workloads: Docker + containerd (or Podman) for runtime, kubelet for orchestration, Prometheus + Grafana for metrics & dashboards, Jaeger for tracing, Vault for secrets management. Covers the 2024-era "production ops" stack.

### Engineer — BUILD
Each module ≤ ~70 LOC .c + ~30 LOC .h. Vault needs a seal/unseal state machine with reason-typed rejections on sealed operations. Expected +90-100 tests.

### Pathfinder — BUILD
Projection: 3408 + ~95 ≈ **3503 passes / 0 fails**. v0.37 crosses the 3.5k test threshold.

## Vote
**5-0 BUILD.**
