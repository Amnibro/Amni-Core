# Guardian Council v1.4.9 — DePIN-Networks Tier

**Date**: 2026-04-19
**Target**: 11007 → 11040 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `helium_iot_gw` — `hmit` — cap — iot_device_count_cap
2. `hivemapper_bee_gw` — `hvbe` — EQ 0xBEE1u — bee_session_id_pin
3. `dimo_connection_gw` — `dmcn` — bitmap — connection_mask
4. `xnet_wifi_gw` — `xnwf` — cap — wifi_tower_count_cap
5. `wifimap_hotspot_gw` — `wfmh` — EQ 0xF1F0u — hotspot_id_pin
6. `natix_drive_gw` — `ntdr` — bitmap — drive_role_mask
7. `farsense_remote_gw` — `frsr` — cap — remote_count_cap

## Council

**Architect**: Dodge pre-existing hlmg/hvmg/dmog/xntg/natx by using variant filenames with distinct prefixes. farsense fresh to tree.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness.

**Scholar**: Hex pins 0xBEE1u / 0xF1F0u use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.5.0 → AI-Inference-Marketplaces (akash_gpu, render_network_rendering, gensyn_trainer, together_ai_compute, bittensor_subnet, ritual_compute, io_net_worker).

**Verdict**: 5/5 proceed.
