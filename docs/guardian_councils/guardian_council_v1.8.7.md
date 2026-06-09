# Guardian Council v1.8.7 — RWA-Extended Sentinel Tier
Date: 2026-04-20

## Lineup
1. ondo_usdy_gw (odus, cap) — Ondo USDY tokenized-yield mint cap
2. maple_cash_gw (mplc, EQ 0x7A5Cu) — Maple Cash institutional pool pin
3. centrifuge_tinlake_gw (cftl, bitmap) — Centrifuge Tinlake pool bitmap
4. backed_bibl_gw (bckb, cap) — Backed bIB01 tokenized-bond mint cap
5. openeden_tbill_gw (oetb, EQ 0x7B11u) — OpenEden TBILL vault pin
6. superstate_ustb_gw (spst, bitmap) — Superstate USTB allocation bitmap
7. matrixdock_stbt_gw (mxdk, cap) — Matrixdock STBT mint cap

## Council Proposals
- **Architect**: RWA-Extended held up with 4 qualifier pivots (ondo/maple/centrifuge/backed bases shipped) + 3 fresh bases (openeden/superstate/matrixdock).
- **Sentinel**: Hex 0x7A5Cu (maple cash), 0x7B11u (tbill) — 0-9/A-F only, unique.
- **Scholar**: RWA-Extended corridor — tokenized-yield (Ondo/OpenEden/Superstate), institutional lending (Maple), tokenized-bonds (Backed/Matrixdock), pool-based RWA (Centrifuge).
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix>.
- **Pathfinder**: +33 passes. 12261 → 12294.

## Majority
Unanimous 5/5 ship.
