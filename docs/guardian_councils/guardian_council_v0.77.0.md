# Guardian Council v0.77.0 — Object Storage SDKs Tier
- **Architect**: 7 single-file storage SDK gateways. No heap, fixed counters.
- **Sentinel**: Per-module typed `rejected_*`: bucket-cap/object-cap/container-cap/region-pin/pool-cap/file-cap/tier-enum.
- **Scholar**: 3 of 7 `_gw` filenames already OWNED (s3_gw, gcs_gw, minio_gw — minio also owns base). Pivot those three to `_sdk_gw` → s3_sdk_gw / gcs_sdk_gw / minio_sdk_gw. Other 4 (azure_blob_gw, ceph_gw, backblaze_b2_gw, wasabi_gw) clean. Chosen prefixes amni_s3sdk_/gcssdk_/abg_/minsdk_/cpg_/b2g_/wbg_ all clean against 567 headers.
- **Engineer**: ~5 lines per .c, Scoop clang.
- **Pathfinder**: Next tier v0.78.0 — Container Runtimes (docker_gw, podman_gw, containerd_gw, crio_gw, runc_gw, kata_gw, gvisor_gw). Pre-check; docker likely owned.
**Vote**: 5/5 ship with `_sdk_gw` pivot for s3/gcs/minio.