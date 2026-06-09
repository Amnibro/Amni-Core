# Guardian Council — v1.0.97 Yield Aggregator Libs

**Date:** 2026-04-19
**Tier:** 7 `_gw` sentinel shims — yield aggregators / auto-compounders.

## Candidates (after heavy substitution)
- badger_gw (bdgg) — Badger sett-count cap
- aura_gw (aurg) — Aura Finance gauge-ID equality pin
- stakedao_gw (sdag) — StakeDAO strategy-type bitmap
- reaperfarm_gw (rpfg) — Reaper Farm vault-count cap
- ribbon_gw (rbbg) — Ribbon Finance vault-ID equality pin
- enzyme_gw (enzg) — Enzyme Finance vault-type bitmap
- tempus_gw (tmpg) — Tempus Finance pool-count cap

## Collision sweep — heaviest yet
Default lineup (yearn/convex/beefy/harvest/idle/pickle/badger) had SIX pre-existing files:
- `yearn_gw.h`, `convex_gw.h`, `beefy_gw.h`, `harvest_gw.h`, `idle_gw.h`, `pickle_gw.h` all present
- `autofarm_gw.h` also present (afmg prefix)
- Only `badger_gw` open from default lineup
Substitute prefix collisions: vprg→vyper, skdg→similarity_kd, atfg→attention_transfer, vspg→vespa, tpsg→typesense, splg→splunk. Final 7 (bdgg/aurg/sdag/rpfg/rbbg/enzg/tmpg) all clean on final sweep. Hex pins 0xAD05u (aura gauge), 0xB1B0u (ribbon vault) — both valid 0-9 A-F.

## Guardian proposals
- **Architect:** Pattern rotation cap/EQ/bitmap/cap/EQ/bitmap/cap held. ✓
- **Sentinel:** Category coverage preserved — Badger (BTC strategies), Aura (Balancer wrapper), StakeDAO (Curve wrapper), Reaper (Fantom/multichain), Ribbon (structured products), Enzyme (on-chain fund mgmt), Tempus (fixed-yield).
- **Scholar:** 6-of-7 default collision rate matches the maturity of the yield-agg category — this is the most crowded sub-ecosystem yet.
- **Engineer:** Expected delta: 9621 → 9654 (+33).
- **Pathfinder:** Next tier candidate: v1.0.98 Liquid Staking Derivatives (lido_gw already exists? sweep first — candidates: rocketpool_gw, stakewise_gw, fraxether_gw, maple_gw, ankrstake_gw, sweetstake_gw, stakedstake_gw).

**Vote:** 5-0 proceed after substitution.
