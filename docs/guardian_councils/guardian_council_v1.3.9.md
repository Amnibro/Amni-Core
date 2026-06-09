---
version: v1.3.9
tier: Cross-Chain Aggregator / Swap-Routing Libs
date: 2026-04-19
---

# Guardian Council v1.3.9 — Cross-Chain Aggregator / Swap-Routing

## Architect
Base aggregators already shipped (debridge_gw/dbrg, squidrouter_gw/sqrg, across_gw/acsg, socketio_gw/skiog). Ship 7 variant modules covering the aggregator/swap-routing layer with fresh filenames and prefixes: socket_bungee (sbng), li_fi (lifg), rango (rngg), debridge_dln (dbdl), squid_router_v2 (sqv2), across_v3 (acv3), symbiosis (symb).

## Sentinel
Grep confirms zero collisions on sbng/lifg/rngg/dbdl/sqv2/acv3/symb. Filename globs confirm socket_bungee, li_fi, rango, debridge_dln, squid_router_v2, across_v3, symbiosis all fresh. Counter field names rejected_bungee_sbng / rejected_route_lifg / rejected_chainmask_rngg / rejected_dlnorder_dbdl / rejected_coralorder_sqv2 / rejected_relaymask_acv3 / rejected_symswap_symb distinct. Hex pins 0x11F1u and 0x59D2u use 0-9 A-F only.

## Scholar
Socket Bungee = Socket's consumer bridging UI layer. Li.Fi = multi-bridge/DEX swap aggregator. Rango = cross-chain meta-aggregator. deBridge DLN = Liquid Network order-flow layer. Squid Router v2 = Axelar-powered swap router Coral release. Across v3 = intents-based optimistic bridge. Symbiosis = cross-chain AMM with threshold ECDSA.

## Engineer
Shape rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap → 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33 test delta. Targets 10677 → 10710.

## Pathfinder
Majority holds. Ship v1.3.9. Next: v1.4.0 — Cross-Chain Intent / Solver Libs (anoma_intent, suave_variant, essential_intent, khalani, uniswap_x, cow_protocol_variant, 1inch_fusion).

## Locked Lineup
1. socket_bungee_gw — sbng — cap — bungee / rejected_bungee_sbng
2. li_fi_gw — lifg — EQ 0x11F1u — lifi_route / rejected_route_lifg
3. rango_gw — rngg — bitmap — rango_chain / rejected_chainmask_rngg
4. debridge_dln_gw — dbdl — cap — dln_order / rejected_dlnorder_dbdl
5. squid_router_v2_gw — sqv2 — EQ 0x59D2u — coral_order / rejected_coralorder_sqv2
6. across_v3_gw — acv3 — bitmap — relay / rejected_relaymask_acv3
7. symbiosis_gw — symb — cap — symswap / rejected_symswap_symb
