# Guardian Council v0.76.0 — Stream Processors Tier
- **Architect**: 7 single-file stream processor gateways. No heap, fixed counters.
- **Sentinel**: Per-module typed `rejected_*`: topic-cap/parallelism-cap/interval-range/subscription-cap/stream-cap/partition-cap/scope-cap.
- **Scholar**: 6 of 7 BASE filenames owned (kafka/kafka_streams/flink/pulsar/redpanda/spark/nats_jetstream); pravega unowned. All 7 `_gw` filenames clean. Owned base prefixes (spark/ks/etc) avoided; chosen prefixes amni_ksg_/fkg_/sgg_/plg_/nsg_/rpg_/pvg_ all clean against 560 headers.
- **Engineer**: ~5 lines per .c, Scoop clang.
- **Pathfinder**: Next tier v0.77.0 — Object Storage SDKs (s3_gw, gcs_gw, azure_blob_gw, minio_gw, ceph_gw, backblaze_b2_gw, wasabi_gw). Heavy collision risk on s3/gcs/minio.
**Vote**: 5/5 ship.