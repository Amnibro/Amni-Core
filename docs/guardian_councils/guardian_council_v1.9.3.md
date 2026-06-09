# Guardian Council v1.9.3 — Stablecoin-Extended Sentinel Tier
Date: 2026-04-20

## Lineup
1. ethena_usde_gw (enud, cap) — Ethena USDe delta-neutral synthetic-dollar cap
2. crvusd_llamma_gw (cvlm, EQ 0x11A3u) — Curve crvUSD LLAMMA AMM pin
3. lybra_peusd_gw (lbpu, bitmap) — Lybra peUSD LSDfi bitmap
4. prisma_mkusd_gw (pmku, cap) — Prisma Finance mkUSD CDP cap
5. resolv_usr_gw (rsur, EQ 0x5285u) — Resolv USR delta-neutral pin
6. agora_ausd_gw (agus, bitmap) — Agora AUSD institutional-stable bitmap
7. gho_aave_gw (ghav, cap) — Aave GHO decentralized-stable mint cap

## Council Proposals
- **Architect**: Privacy-core (railgun×2/aztec×2/namada/penumbra×2/nocturne×2) and DePIN-Compute (io_net×2/gensyn×2/render×3/nosana×2/ritual×2) saturated. Identity-extended (worldcoin×2/humanity/polygon_id×2/holonym/semaphore/gitcoin_passport) saturated. Stablecoin-Extended corridor opens: ethena/crvusd/lybra/prisma/resolv/agora/gho all clean.
- **Sentinel**: Hex 0x11A3u (crvusd LLAMMA), 0x5285u (resolv) — 0-9/A-F only, unique vs prior tiers.
- **Scholar**: 2025-26 stablecoin stack: Ethena USDe (delta-neutral synthetic), Curve crvUSD LLAMMA (continuous-liquidation), Lybra peUSD (LSD-backed), Prisma mkUSD (LST CDP), Resolv USR (delta-neutral backed), Agora AUSD (institutional), Aave GHO (AMM-integrated CDP).
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12459 → 12492. Extends 1.9.x line.

## Majority
Unanimous 5/5 ship.
