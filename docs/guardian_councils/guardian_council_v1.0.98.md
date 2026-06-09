# Guardian Council — v1.0.98 Liquid Staking Derivatives Libs

**Date:** 2026-04-19
**Tier:** 7 `_gw` sentinel shims — liquid staking derivative issuers.

## Candidates (final)
- rocketpool_gw (rktg) — Rocket Pool minipool-count cap
- stakewise_gw (skwg) — StakeWise vault-ID equality pin
- fraxether_gw (fetg) — Frax Ether frxETH-type bitmap
- ankrstake_gw (aksg) — Ankr Staking validator-count cap
- maple_gw (mplg) — Maple Finance pool-ID equality pin
- swellnetwork_gw (swng) — Swell Network swETH-type bitmap
- lido_gw (lidg) — Lido node-operator-count cap

## Collision sweep
Default lineup (rocketpool/stakewise/fraxether/ankrstake/maple/swellnetwork/mantle_lsd) — all 7 filenames clean.
Prefix collisions forced 4 pivots: ankg→ankr_gw (wallet/endpoint), frxg→frax_gw (stablecoin algo), mntg→manticore_gw, mtlg→metal_gw (threadgroup mem), frtg→fortify_gw (rule cap). mantle_lsd swapped out for lido_gw (lidg clean, Lido being the dominant LSD).
Final prefix set (rktg/skwg/fetg/aksg/mplg/swng/lidg) verified clean on final sweep.
Hex pins 0x5A4Eu (stakewise vault), 0x4A7Cu (maple pool) — both valid 0-9 A-F only.

## Guardian proposals
- **Architect:** Pattern rotation cap/EQ/bitmap/cap/EQ/bitmap/cap held. ✓
- **Sentinel:** Category coverage preserved — Lido + Rocket Pool (ETH native), Frax Ether (algorithmic), Ankr (multichain), Swell (modular), StakeWise (permissioned vaults), Maple (private credit adj.).
- **Scholar:** Frax/Ankr existing modules are **non-LSD**: frax_gw = stablecoin, ankr_gw = endpoint-mask RPC gateway. New LSD shims are orthogonal — no semantic duplication.
- **Engineer:** Expected delta: 9654 → 9687 (+33). Compile via clang `@file` response-file per v1.0.97 convention.
- **Pathfinder:** Next tier candidate: v1.0.99 Perpetuals / Derivatives DEX Libs (gmx_gw, dydx_gw, perpetualprotocol_gw, gains_gw, kwenta_gw, level_gw, hyperliquid_gw).

**Vote:** 5-0 proceed.
