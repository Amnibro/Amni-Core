# Guardian Council v1.4.6 — MPC-Wallet-Extensions Tier

**Date**: 2026-04-19
**Target**: 10908 → 10941 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `fireblocks_mpc_gw` — `fbmp` — cap — workspace_count_cap
2. `zengo_tss_gw` — `zntg` — EQ 0x2E60u — tss_session_id_pin
3. `lit_protocol_pkp_gw` — `lpkp` — bitmap — pkp_scope_mask
4. `threshold_network_ecdsa_gw` — `tnec` — cap — ecdsa_signer_count_cap
5. `silence_labs_mpc_gw` — `slmp` — EQ 0x5111u — silent_session_id_pin
6. `sodot_mpc_network_gw` — `sdmn` — bitmap — node_role_mask
7. `party_signer_v2_gw` — `pv2g` — cap — party_count_cap

## Council

**Architect**: Only pre-existing file is lit_protocol_gw (prefix litg); lit_protocol_pkp_gw variant + lpkp prefix dodge it cleanly.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness.

**Scholar**: Hex pins 0x2E60u / 0x5111u use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.4.7 → Privacy-Coin-Bridges (railgun_shielded, aztec_portal, penumbra_ics20, namada_shielded, nocturne_stealth, elusiv_warden, zkbob_ramp).

**Verdict**: 5/5 proceed.
