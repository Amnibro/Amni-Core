# Guardian Council v1.7.1 — DePIN-extended sentinel tier

## Proposed lineup (7 modules, cap/EQ/bitmap rotation)
1. pocket_portal_gw (pkpt) — cap — pocket_relay_cap
2. livepeer_transcode_gw (lvtr) — EQ 0x7EADu — livepeer_transcode_pin
3. ankr_rpc_gw (akrp) — bitmap 0x3Fu — ankr_rpc_mask
4. arweave_perma_gw (arpm) — cap — arweave_perma_cap
5. golem_compute_gw (glcp) — EQ 0xC0DEu — golem_compute_pin
6. fluence_serverless_gw (flsv) — bitmap 0x1Fu — fluence_serverless_mask
7. swan_zk_gw (swzk) — cap — swan_zk_cap

## Architect
Extends v1.7.0 DePIN-net anchor with adjacent rails: Pocket (RPC relay), Livepeer (video transcode), Ankr (RPC gateway), Arweave (permaweb storage), Golem (compute), Fluence (serverless), Swan (ZK storage). Full sub-domain coverage. APPROVE.

## Sentinel
Hex pins 0x7EADu, 0xC0DEu — 0-9 A-F only, clean. Counter suffixes typed by prefix. APPROVE.

## Scholar
Pre-check: 0 prefix collisions, 0 filename collisions. Existing arweave_gw/ankr_gw/golem_gw/livepeer_gw are distinct sibling shims with non-overlapping names. APPROVE.

## Engineer
Rotation cap-EQ-bitmap-cap-EQ-bitmap-cap = 33 passes. 11733→11766 target. APPROVE.

## Pathfinder
v1.7.x branch continues toward full DePIN sub-domain saturation. Swan ZK at tail sets up potential v1.7.2 ZK-rails pivot. APPROVE.

## Verdict
5/5 APPROVE. Ship v1.7.1.
