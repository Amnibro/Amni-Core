# Guardian Council v0.79.0 — Service Meshes Tier
- **Architect**: 7 single-file mesh gateways. No heap, fixed counters.
- **Sentinel**: Per-module typed `rejected_*`: vs-cap/inject-mode/ttl/cluster-cap/zone-cap/middleware-depth/identity-cap.
- **Scholar**: Zero collisions on either axis (no base, no _gw, no prefix). Chosen prefixes amni_isg_/lkg_/csg_/evg_/kmg_/tmg_/cmg_ all clean against 581 headers.
- **Engineer**: ~5 lines per .c, Scoop clang.
- **Pathfinder**: Next tier v0.80.0 [milestone] — API Gateways (kong_gw, tyk_gw, apigee_gw, krakend_gw, gloo_gw, ambassador_gw, zuul_gw). Pre-check both axes; kong/tyk likely fine.
**Vote**: 5/5 ship.