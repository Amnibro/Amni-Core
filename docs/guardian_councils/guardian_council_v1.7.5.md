# Guardian Council v1.7.5 — Intent-layers sentinel tier

## Proposed lineup (7 modules, cap/EQ/bitmap rotation)
1. cowswap_solver_gw (cwsv) — cap — cowswap_solver_cap
2. uniswapx_order_gw (uxor) — EQ 0x04DAu — uniswapx_order_pin
3. oneinch_limit_gw (oilm) — bitmap 0x3Fu — oneinch_limit_mask (pivoted from oneinch_fusion)
4. odos_intent_gw (odin) — cap — odos_intent_cap
5. reservoir_relay_gw (rvrl) — EQ 0xAE5Eu — reservoir_relay_pin
6. bebop_jam_gw (bbjm) — bitmap 0x1Fu — bebop_jam_mask
7. hashflow_rfq_gw (hfrq) — cap — hashflow_rfq_cap

## Architect
Covers intent/DEX-aggregator/RFQ stack: CowSwap (batch auction), UniswapX (Dutch orders), 1inch Limit, Odos, Reservoir (NFT relay), Bebop JAM, Hashflow RFQ. Complete intent+RFQ coverage. APPROVE.

## Sentinel
Hex pins 0x04DAu (uniswapx), 0xAE5Eu (reservoir) — 0-9 A-F only. Masks clean. APPROVE.

## Scholar
Pivot: oneinch_fusion_gw collision → oneinch_limit_gw. 6 others clean (cowswap_gw, uniswapx_gw, etc. are distinct sibling filenames). APPROVE.

## Engineer
cap-EQ-bitmap-cap-EQ-bitmap-cap = 33 passes. 11865→11898. APPROVE.

## Pathfinder
Seeds v1.7.6+ with keeper/automation and DePIN-saturation still available. APPROVE.

## Verdict
5/5 APPROVE. Ship v1.7.5.
