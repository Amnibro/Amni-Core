# Guardian Council — v1.7.8 Restaking-extended Sentinel Tier

Date: 2026-04-20
Target: 11964 → 11997 (+33).

## Lineup (Cap/EQ/bitmap rotation)
1. eigenpie_mlrt_gw (egpe) — cap on Eigenpie mLRT mint count
2. swell_liquid_gw (swll) — EQ pin 0x57EDu on Swell Liquid Restaking magic
3. puffer_carousel_gw (pfcr) — bitmap on Puffer Carousel point-rotation bits
4. inception_lrt_gw (incp) — cap on InceptionLRT restake count
5. tokemak_autopilot_gw (tkap) — EQ pin 0x70CEu on Tokemak Autopilot magic
6. origin_oeth_gw (oroe) — bitmap on Origin OETH vault-strategy bits
7. frax_sfrx_gw (frsx) — cap on Frax sfrxETH/sfrxUSD stake count

## Collisions Resolved
- swell: swellnetwork / swell_rswellx shipped → swell_liquid_gw qualifier.
- puffer: puffer_nufi / puffer_pufeth shipped → puffer_carousel_gw qualifier.
- frax: frax_gw / fraxether / fraxtal shipped → frax_sfrx_gw qualifier.
- eigenpie / inception / tokemak / origin bases all clean.

## Guardians
1. **Architect** — Restaking-extended complements v1.6.8 core (eigenlayer/symbiotic/karak/babylon/renzo/kelp/etherfi). Approve.
2. **Sentinel** — All prefixes digit-free (egpe/swll/pfcr/incp/tkap/oroe/frsx); hex pins 0x57EDu/0x70CEu both use only 0-9 A-F and not previously used. Approve.
3. **Scholar** — Cap/EQ/bitmap rotation honored. Approve.
4. **Engineer** — Single-file shims, fixed struct, zero heap, typed rejected counters. Approve.
5. **Pathfinder** — Approaching 12000; keep cadence steady, avoid flashy detours. Approve.

**Verdict:** 5-0 GO. Ship.
