# Guardian Council v1.4.4 — DAO-Tooling Tier

**Date**: 2026-04-19
**Target**: 10842 → 10875 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `snapshot_x_gw` — `snxg` — cap — space_count_cap
2. `tally_dao_gw` — `tldg` — EQ 0x7A10u — dao_id_pin
3. `aragon_osx_gw` — `aosx` — bitmap — plugin_mask
4. `boardroom_api_gw` — `brag` — cap — query_count_cap
5. `safe_multisig_guard_gw` — `smsg` — EQ 0x5A5Eu — guard_id_pin
6. `llama_xyz_dao_gw` — `lxdg` — bitmap — badge_mask
7. `goldsky_subgraph_gw` — `gdsk` — cap — subgraph_count_cap

## Council

**Architect**: Dodge pre-existing snsg/tlyg/arag/brmg/safg/sasg + ML llama prefixes (lcpp/lli/lgd/llfg/lcqg). Variant-suffix filenames clear.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness across crowded DAO domain.

**Scholar**: Hex pins 0x7A10u / 0x5A5Eu use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.4.5 → Oracle-Extensions (chainlink_functions, pyth_pull, redstone_classic variants, API3_dAPI, supra_push, dia_oracle_x, umbrella_network).

**Verdict**: 5/5 proceed.
