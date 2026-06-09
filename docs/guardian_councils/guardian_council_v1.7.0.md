# Guardian Council v1.7.0 — DePIN-net sentinel tier

## Proposed lineup (7 modules, cap/EQ/bitmap rotation)
1. render_rndr_gw (rdrn) — cap — render_job_cap
2. akash_dcloud_gw (akcd) — EQ 0xACD1u — akash_lease_pin
3. filecoin_storage_gw (fcst) — bitmap 0x3Fu — filecoin_deal_mask
4. helium_lorawan_gw (hmlw) — cap — helium_packet_cap (pivoted from helium_iot)
5. theta_video_gw (thvd) — EQ 0x7E7Au — theta_stream_pin
6. iotex_machinefi_gw (iomf) — bitmap 0x1Fu — iotex_device_mask
7. streamr_pubsub_gw (strp) — cap — streamr_topic_cap

## Architect
Keep the DePIN domain cohesive — all 7 target decentralized-physical-infra rails (compute/storage/wireless/video/IoT/pubsub). Render+Akash+Filecoin cover compute/storage; Helium+IoTeX cover wireless/IoT; Theta covers video; Streamr covers pubsub. One module per sub-domain = no overlap. APPROVE.

## Sentinel
Hex pins verified 0-9 A-F only: 0xACD1, 0x7E7A — both clean. Bitmap masks (0x3Fu, 0x1Fu) are pure hex. Counter names typed with `_<prefix>` suffix to prevent domain-term collision. APPROVE.

## Scholar
helium_iot_gw collision resolved via pivot to helium_lorawan_gw (hmlw) — distinct filename + prefix. 6 other prefixes + filenames pre-checked clean. No Glob overlap with render_gw, akash_gw, filecoin_gw, theta_gw, iotex_gw, streamr_gw existing sibling shims. APPROVE.

## Engineer
Cap/EQ/bitmap rotation = cap-EQ-bitmap-cap-EQ-bitmap-cap → 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33 new passes. Target 11700→11733 consistent with prior tiers. APPROVE.

## Pathfinder
Series-opener for v1.7.x DePIN branch — establishes the DePIN-net anchor for future v1.7.1+ tiers (possible v1.7.1 extensions: Pocket, Livepeer, Ankr, Arweave, Golem, etc.). Forward-compatible. APPROVE.

## Verdict
5/5 APPROVE. Ship v1.7.0 with lineup above.
