# Guardian Council v1.9.1 — Liquidity-Layer Concentrated-Managers Sentinel Tier
Date: 2026-04-20

## Lineup
1. arrakis_vault_gw (arks, cap) — Arrakis V2 automated-LP vault cap
2. gamma_hypervisor_gw (gmhv, EQ 0x6AFFu) — Gamma Hypervisor pin
3. ichi_yield_gw (ichi, bitmap) — ICHI Yield IQ single-sided bitmap
4. maverick_boost_gw (mvbs, cap) — Maverick Boosted Position cap
5. algebra_farm_gw (algf, EQ 0xA164u) — Algebra concentrated-liquidity farm pin
6. sorella_angstrom_gw (srag, bitmap) — Sorella Angstrom MEV-aware AMM bitmap
7. mento_fx_gw (mnfx, cap) — Mento FX stable-pair cap

## Council Proposals
- **Architect**: Restaking/Oracle/DA all saturated (eigen×7, symbiotic×3, karak×3, pyth×4, chainlink×5, redstone×4, api3×4, celestia×3, avail×2). Liquidity-Layer concentrated-manager corridor entirely open.
- **Sentinel**: Hex 0x6AFFu (gamma), 0xA164u (algebra) — 0-9/A-F only, unique vs prior tiers.
- **Scholar**: 2025-26 concentrated-LP vault-manager stack on top of Uni-v3/v4 forks: Arrakis/Gamma/ICHI/Maverick/Algebra; Sorella Angstrom for MEV-aware AMM; Mento for stable FX.
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12393 → 12426. Extends 1.9.x line.

## Majority
Unanimous 5/5 ship.
