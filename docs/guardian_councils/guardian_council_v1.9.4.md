# Guardian Council v1.9.4 — Perp-DEX-Extended Sentinel Tier
Date: 2026-04-20

## Lineup
1. paradex_perp_gw (pdxp, cap) — Paradex StarkNet perp cap
2. avantis_leverage_gw (avlv, EQ 0xA71Au) — Avantis leverage pin
3. perennial_market_gw (prmk, bitmap) — Perennial V2 market bitmap
4. synfutures_oyster_gw (syfo, cap) — SynFutures Oyster AMM cap
5. satori_order_gw (stro, EQ 0x5A70u) — Satori orderbook pin
6. rabbitx_match_gw (rbxm, bitmap) — RabbitX matching bitmap
7. orderly_network_gw (ordn, cap) — Orderly Network omnichain cap

## Council Proposals
- **Architect**: Perp-DEX-Extended corridor mostly open: paradex/avantis/perennial/synfutures/satori/rabbitx/orderly all clean. aevo/vertex/apex/kwenta/gains already shipped with variants.
- **Sentinel**: Hex 0xA71Au (avantis), 0x5A70u (satori) — 0-9/A-F only, unique vs prior tiers.
- **Scholar**: 2025-26 perp-DEX stack: Paradex (StarkNet perp), Avantis (Base leverage), Perennial (peer-to-pool), SynFutures Oyster (single-sided AMM), Satori (BNB perp), RabbitX (Starkware orderbook), Orderly (omnichain perp infra).
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12492 → 12525. Extends 1.9.x line.

## Majority
Unanimous 5/5 ship.
