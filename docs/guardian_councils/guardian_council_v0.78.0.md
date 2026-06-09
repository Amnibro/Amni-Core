# Guardian Council v0.78.0 — Container Runtimes Tier
- **Architect**: 7 single-file runtime gateways. No heap, fixed counters.
- **Sentinel**: Per-module typed `rejected_*`: image-cap/pod-cap/namespace-cap/sandbox-cap/cgroup-version/vm-cap/syscall-blocked.
- **Scholar**: 2 of 7 BASE names owned (docker, containerd). All 7 `_gw` filenames clean. Prefix amni_rng_ owned by RNG → runc_gw uses amni_rcg_ instead. Chosen prefixes amni_dkg_/pmg_/ctg_/crg_/rcg_/ktg_/gvg_ all clean against 574 headers.
- **Engineer**: ~5 lines per .c, Scoop clang.
- **Pathfinder**: Next tier v0.79.0 — Service Meshes (istio_gw, linkerd_gw, consul_gw, envoy_gw, kuma_gw, traefik_mesh_gw, cilium_mesh_gw). Likely heavy collisions on consul/envoy/traefik.
**Vote**: 5/5 ship.