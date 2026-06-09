# Guardian Council v1.4.5 — Oracle-Extensions Tier

**Date**: 2026-04-19
**Target**: 10875 → 10908 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `chainlink_functions_gw` — `clfn` — cap — function_call_count_cap
2. `pyth_entropy_gw` — `pthe` — EQ 0x9371u — entropy_request_id_pin (substituted for pyth_pull_gw which pre-exists)
3. `redstone_classic_gw` — `rscl` — bitmap — classic_node_mask
4. `api3_oev_gw` — `ap3o` — cap — oev_auction_count_cap (substituted for api3_dapi_gw which pre-exists)
5. `supra_push_gw` — `supp` — EQ 0x5A9Au — push_channel_id_pin
6. `dia_oracle_x_gw` — `diox` — bitmap — oracle_x_mask
7. `umbrella_network_gw` — `umbn` — cap — network_count_cap

## Council

**Architect**: Dodge pre-existing clhg/clfe/pthg/pthp/rdsg/rstm/ap3g/ap3d/supg/diag/dxyl/umbg/dlcg by pivoting pyth_pull→pyth_entropy and api3_dapi→api3_oev.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness (rejected_function_call_clfn vs rejected_feed_count).

**Scholar**: Hex pins 0x9371u / 0x5A9Au use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.4.6 → MPC-Wallet-Extensions (fireblocks_mpc, zengo_tss, lit_protocol_pkp, threshold_network_ecdsa, silence_labs_mpc, sodot_mpc_network, party_signer_v2).

**Verdict**: 5/5 proceed.
