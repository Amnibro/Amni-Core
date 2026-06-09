---
version: v1.3.8
tier: Cross-Chain Bridge / Messaging Variants Libs
date: 2026-04-19
---

# Guardian Council v1.3.8 — Cross-Chain Bridge / Messaging Variants

## Architect
Seven base bridge modules already shipped (wormhole, layerzero, axelar, hyperlane, celer, connext) with prefixes wmhg/lzog/axeg/hplg/clrg/cnxg. Land variant modules (wormhole_ntt, layerzero_v2, axelar_its, hyperlane_v3, ccip_universal, celer_im, connext_amarok) with fresh prefixes wmnt/lzv2/axit/hlv3/ccpu/celm/cnam so each protocol's next-gen spec has a dedicated sentinel without touching base.

## Sentinel
Grep confirms: zero prefix collisions on wmnt/lzv2/axit/hlv3/ccpu/celm/cnam. Filename glob confirms: all seven variant files fresh. Counter names rejected_transfer_wmnt / rejected_packet_lzv2 / rejected_linkmask_axit / rejected_dispatch_hlv3 / rejected_message_ccpu / rejected_executemask_celm / rejected_route_cnam are clean. Hex pins 0x7E72u and 0xCC17u use 0-9 A-F only.

## Scholar
Wormhole NTT = Native Token Transfers. LayerZero v2 = next-gen endpoint. Axelar ITS = Interchain Token Service. Hyperlane v3 = permissionless sovereign consensus. CCIP = Chainlink Cross-Chain Interoperability Protocol (universal messaging). Celer IM = Inter-chain Messaging. Connext Amarok = xcall-based network upgrade. Each is the bridging protocol's flagship modern spec.

## Engineer
Shape rotation per tier standard: cap, EQ, bitmap, cap, EQ, bitmap, cap → 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33 test delta. Targets 10644 → 10677.

## Pathfinder
Majority holds. Ship v1.3.8. Next target: v1.3.9 — Cross-Chain Aggregator / Swap-Routing variants (socket_bungee, li_fi, rango, debridge, squid_router, across_variant, symbiosis).

## Locked Lineup
1. wormhole_ntt_gw — wmnt — cap — transferred / rejected_transfer_wmnt
2. layerzero_v2_gw — lzv2 — EQ 0x7E72u — enqueued / rejected_packet_lzv2
3. axelar_its_gw — axit — bitmap — linked / rejected_linkmask_axit
4. hyperlane_v3_gw — hlv3 — cap — dispatched / rejected_dispatch_hlv3
5. ccip_universal_gw — ccpu — EQ 0xCC17u — emitted / rejected_message_ccpu
6. celer_im_gw — celm — bitmap — executed / rejected_executemask_celm
7. connext_amarok_gw — cnam — cap — routed / rejected_route_cnam
