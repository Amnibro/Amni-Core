# Guardian Council — v1.8.2 DEX-Perps-Extended Sentinel Tier

Date: 2026-04-20
Target: 12096 → 12129 (+33).

## Lineup (Cap/EQ/bitmap rotation)
1. jupiter_perps_gw (jupp) — cap on Jupiter perp position count
2. drift_perp_gw (drfp) — EQ pin 0xD71Fu on Drift vAMM magic
3. gmx_synthetic_gw (gmxs) — bitmap on GMX v2 synthetic-market bits
4. hyperliquid_hlp_gw (hlhp) — cap on Hyperliquid HLP vault deposit cap
5. vertex_edge_gw (vred) — EQ pin 0xED6Eu on Vertex Edge magic
6. apex_omni_gw (apxo) — bitmap on Apex Omni cross-chain bits
7. aevo_options_gw (aevo) — cap on Aevo options contract count

## Collisions Resolved
- jupiter / drift / gmx / hyperliquid / vertex / apex bases all shipped → all pivoted to qualifier forms (perps / perp / synthetic / hlp / edge / omni).
- aevo entirely new.
- Prefix `drft` would collide directionally with drift_gw namespace → used `drfp` (drift-perp).

## Guardians
1. **Architect** — Perps/options DEXes deserve dedicated shims; distinct from v1.7.5 intent layer. Approve.
2. **Sentinel** — Prefixes digit-free (jupp/drfp/gmxs/hlhp/vred/apxo/aevo); hex pins 0xD71Fu, 0xED6Eu valid & unique. Approve.
3. **Scholar** — Cap/EQ/bitmap rotation honored. Approve.
4. **Engineer** — Pattern unchanged. Approve.
5. **Pathfinder** — Healthy cadence. Approve.

**Verdict:** 5-0 GO. Ship.
