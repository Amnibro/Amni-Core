---
version: v1.4.0
tier: Cross-Chain Intent / Solver Libs
date: 2026-04-19
---

# Guardian Council v1.4.0 — Cross-Chain Intent / Solver

## Architect
All 7 base intent/solver modules shipped (anoma/anmg, suave/svag, essential/esntl, khalani/khlg, uniswapx/unxg, cow_protocol/cwpg, oneinch_fusion/oifg). Ship 7 second-layer variants covering the next-stratum spec of each solver: anoma_mempool, suave_mevm, essential_dsl, khalani_mofn, uniswap_x_v2, cow_protocol_ethflow, oneinch_fusion_plus.

## Sentinel
Grep confirms zero collisions on anmp/svmv/edsl/khmf/ux2g/cwef/oifp. Filename globs confirm all 7 variant files fresh. Counter field names rejected_mempool_anmp / rejected_mevmblock_svmv / rejected_dslmask_edsl / rejected_mofnmsg_khmf / rejected_ux2order_ux2g / rejected_ethflowmask_cwef / rejected_fusionplus_oifp distinct. Hex pins 0x5E7Au and 0xAD02u use 0-9 A-F only.

## Scholar
Anoma mempool = shielded-intent mempool. Suave MEVM = MEV-aware EVM execution layer. Essential DSL = constraint-check domain-specific language. Khalani Mofn = Message of Field Network routing. Uniswap X v2 = next-gen Dutch-auction filler spec. CoW Protocol EthFlow = ETH→ERC20 one-click flow extension. 1inch Fusion+ = cross-chain Fusion auctions.

## Engineer
Shape rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap → 33 test delta. Targets 10710 → 10743.

## Pathfinder
Majority holds. Ship v1.4.0. Next: v1.4.1 — MEV / Block-Building Libs (flashbots_relay, mev_boost_relay, titan_builder, rsync_builder, beaverbuild, bob_builder, eden_rpc).

## Locked Lineup
1. anoma_mempool_gw — anmp — cap — mempool_intent / rejected_mempool_anmp
2. suave_mevm_gw — svmv — EQ 0x5E7Au — mevm_block / rejected_mevmblock_svmv
3. essential_dsl_gw — edsl — bitmap — dsl_constraint / rejected_dslmask_edsl
4. khalani_mofn_gw — khmf — cap — mofn_msg / rejected_mofnmsg_khmf
5. uniswap_x_v2_gw — ux2g — EQ 0xAD02u — ux2_order / rejected_ux2order_ux2g
6. cow_protocol_ethflow_gw — cwef — bitmap — ethflow / rejected_ethflowmask_cwef
7. oneinch_fusion_plus_gw — oifp — cap — fusionplus_auction / rejected_fusionplus_oifp
