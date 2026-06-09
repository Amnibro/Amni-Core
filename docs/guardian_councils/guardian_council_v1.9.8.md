# Guardian Council — v1.9.8 Yield-Aggregator-Extended Sentinel Tier

**Lineup (cap-EQ-bitmap-cap-EQ-bitmap-cap):**
1. sommelier_cellar_gw (smce, cap) — Sommelier Cellar cap
2. kamino_vault_gw (kmvt, EQ 0xCA15u) — Kamino vault pin
3. marinade_stake_gw (mrsk, bitmap) — Marinade stake bitmap
4. francium_lever_gw (frlv, cap) — Francium leveraged-yield cap
5. notional_fcash_gw (ntfc, EQ 0xFCA5u) — Notional fCash pin
6. ipor_interest_gw (iprn, bitmap) — IPOR interest-swap bitmap
7. origin_defi_ousd_gw (odou, cap) — Origin Protocol OUSD cap

**Architect:** Yield base corridor saturated (yearn, aura, autofarm, beefy, convex, harvest, idle, pendle, reaperfarm, stakedao, tempus). Pivoted to distinct extended venues spanning Solana-yield (Kamino/Marinade/Francium), EVM-structured (Sommelier/Notional/IPOR/Origin).
**Sentinel:** Prefix scan clean: smce/kmvt/mrsk/frlv/ntfc/iprn/odou all unused. Hex pins 0xCA15u / 0xFCA5u unique vs prior tiers.
**Scholar:** Covers Cellar-based active vaults (Sommelier), concentrated-liquidity LST (Kamino), liquid-staking (Marinade), leveraged-yield (Francium), fixed-rate (Notional fCash), interest-rate-swap (IPOR), and rebasing stablecoin (Origin OUSD).
**Engineer:** Same shim. Typed rejection counters: rejected_cellar_smce / rejected_vault_kmvt / rejected_stake_mrsk / rejected_lever_frlv / rejected_fcash_ntfc / rejected_interest_iprn / rejected_ousd_odou.
**Pathfinder:** Majority GREEN. Ship.
