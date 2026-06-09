# Guardian Council v1.4.7 — Privacy-Coin-Bridges Tier

**Date**: 2026-04-19
**Target**: 10941 → 10974 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `railgun_shielded_gw` — `rgsd` — cap — shield_count_cap
2. `aztec_portal_gw` — `azpt` — EQ 0xA27Cu — portal_id_pin
3. `penumbra_ics20_gw` — `pnic` — bitmap — ics20_channel_mask
4. `namada_shielded_gw` — `nmsh` — cap — masp_note_count_cap
5. `nocturne_stealth_gw` — `ncst` — EQ 0xC70Fu — stealth_session_id_pin
6. `elusiv_warden_gw` — `elwd` — bitmap — warden_role_mask
7. `zkbob_ramp_gw` — `zkbr` — cap — ramp_count_cap

## Council

**Architect**: Greenfield tier — zero collisions on filenames or prefixes. Clean sweep.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness.

**Scholar**: Hex pins 0xA27Cu / 0xC70Fu use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.4.8 → ReFi-Climate-Markets (toucan_bct, klima_dao_bond, moss_mco2, nori_removal, regen_ledger, flowcarbon_goddess, senken_registry).

**Verdict**: 5/5 proceed.
