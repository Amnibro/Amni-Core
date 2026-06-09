# Guardian Council v1.2.2 — RWA (Real World Asset) Libs

**Date:** 2026-04-19
**Target:** 10116 → 10149 (+33 passes)

## Lineup (cap/EQ/bitmap rotation)
1. centrifuge_gw (ctrg) — cap — pool_count_cap
2. goldfinch_gw (gldg) — EQ — tranche_id_pin 0x901Du
3. ondo_gw (ondg) — bitmap — product_type_mask
4. backed_gw (bkdg) — cap — token_count_cap
5. realt_gw (rltg) — EQ — property_id_pin 0x4EA1u
6. tangible_gw (tngg) — bitmap — asset_class_mask
7. truefi_gw (tfig, substitute for maple — Maple Finance pre-existed) — cap — portfolio_count_cap

## Architect
RWA lane is mostly virgin — only maple_gw pre-existed (Maple Finance is the most-shipped name in the credit-RWA category). Pivoted by substituting TrueFi (tfig). Six fresh files, one substitution; near-clean tier.

## Sentinel
Sweep: maple_gw pre-existed (substituted with truefi). All 7 final prefixes (ctrg/gldg/ondg/bkdg/rltg/tngg/tfig) zero matches. Hex pins 0x901Du and 0x4EA1u use 0-9 A-F only.

## Scholar
Centrifuge (real-world asset structured pools), Goldfinch (uncollateralized credit), Ondo (tokenized treasuries OUSG/USDY), Backed (tokenized ETFs/bonds), RealT (fractional real-estate), Tangible (gold/wine/real-estate baskets), TrueFi (institutional uncollateralized credit). Strong cross-asset coverage (credit + real-estate + treasuries + commodities).

## Engineer
Same shape, same ceremony. Append to Makefile after kelp_gw.c. test_kernel.c 3-edit sequence after test_kelp_gw. Compile via @file response-file (1509 srcs).

## Pathfinder
Forward horizon: v1.2.3 ZK Proving / Coprocessor tier (Risc Zero/SP1/Jolt/Nexus/Brevis/Axiom/Lagrange) or AVS-specific tier.

## Decision
**UNANIMOUS SHIP** — single substitution; ceremony unchanged.
