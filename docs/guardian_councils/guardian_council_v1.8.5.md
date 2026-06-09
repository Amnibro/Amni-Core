# Guardian Council v1.8.5 — Bitcoin-DeFi Sentinel Tier
Date: 2026-04-20

## Lineup
1. sovryn_zero_gw (svnz, cap) — Sovryn Zero DLLR stablecoin mint cap
2. alex_orderbook_gw (alxo, EQ 0xA1ECu) — ALEX orderbook Stacks pin
3. velar_perp_gw (vlrp, bitmap) — Velar perps router bitmap
4. stackingdao_stx_gw (sdao, cap) — StackingDAO liquid-staked STX cap
5. zest_protocol_gw (zstp, EQ 0x2E57u) — Zest BTC lending pin
6. threshold_tbtc_gw (thtb, bitmap) — Threshold tBTC minter bitmap
7. babylon_finality_gw (bbfn, cap) — Babylon finality-provider cap

## Council Proposals
- **Architect**: DEX-Aggregators saturated (1inch/odos/kyber/paraswap/matcha/cowswap/bebop all shipped with multiple variants). DePIN-extended-2 also saturated (akash×5 / flux×3 / ankr×5 shipped). Pivoted to Bitcoin-DeFi.
- **Sentinel**: threshold_tbtc disambiguates from threshold_network_ecdsa (shipped). babylon_finality disambiguates from babylon_gw / babylon_btc_stake. Digit-free: alex_brc20 → alex_orderbook.
- **Scholar**: Bitcoin-DeFi corridor — Sovryn/Velar/StackingDAO/Zest/ALEX are Stacks-anchored, Threshold/Babylon canonical BTC-yield rails.
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12195 → 12228.

## Majority
Unanimous 5/5 ship — DePIN pivot saved the tier.
