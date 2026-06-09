# Guardian Council v1.4.8 — ReFi-Climate-Markets Tier

**Date**: 2026-04-19
**Target**: 10974 → 11007 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `toucan_bct_gw` — `tcbc` — cap — bct_tonne_count_cap
2. `klima_dao_bond_gw` — `kdbd` — EQ 0x8B0Du — bond_id_pin
3. `moss_mco2_gw` — `msmc` — bitmap — mco2_project_mask
4. `nori_removal_gw` — `nori` — cap — removal_tonne_cap
5. `regen_ledger_gw` — `rgln` — EQ 0xE6E6u — ledger_session_id_pin
6. `flowcarbon_goddess_gw` — `fcgd` — bitmap — goddess_tier_mask
7. `senken_registry_gw` — `snkn` — cap — registry_count_cap (pivoted from snkg which clashes with snyk_code_gw)

## Council

**Architect**: snkg prefix taken by snyk_code_gw — pivoted senken to snkn. All filenames fresh.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness.

**Scholar**: Hex pins 0x8B0Du / 0xE6E6u use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.4.9 → DePIN-Networks (helium_iot, hivemapper_bee, dimo_connection, xnet_wifi, wifimap_hotspot, natix_drive, farsense_remote).

**Verdict**: 5/5 proceed.
