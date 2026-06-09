# Guardian Council v1.7.3 — MPC/TEE sentinel tier

## Proposed lineup (7 modules, cap/EQ/bitmap rotation)
1. phala_tee_gw (phte) — cap — phala_tee_cap
2. oasis_sapphire_gw (ossp) — EQ 0xA515u — oasis_runtime_pin
3. secret_network_gw (scnt) — bitmap 0x3Fu — secret_compute_mask
4. marlin_oyster_gw (mloy) — cap — marlin_oyster_cap
5. signal_protocol_gw (sgpr) — EQ 0x519Au — signal_session_pin
6. anoma_shielded_gw (ansh) — bitmap 0x1Fu — anoma_shielded_mask (pivoted from anoma_intent)
7. intmax_l2_gw (imxl) — cap — intmax_l2_cap

## Architect
Privacy/confidential-compute layer: Phala (TEE), Oasis Sapphire (confidential EVM), Secret (encrypted contracts), Marlin Oyster (enclave-as-a-service), Signal (E2EE protocol), Anoma (shielded pool), IntMax (stateless L2). Clean MPC+TEE sub-domain split. APPROVE.

## Sentinel
Hex pins 0xA515u (oasis), 0x519Au (signal) — 0-9 A-F only. Masks 0x3F/0x1F clean. APPROVE.

## Scholar
Pivot: anoma_intent_gw collision → anoma_shielded_gw. 6 others clean (phala_gw / signal.h / signalproto_gw / signalwire_gw all distinct filenames). APPROVE.

## Engineer
cap-EQ-bitmap-cap-EQ-bitmap-cap = 33 passes. 11799→11832. APPROVE.

## Pathfinder
Opens confidential-compute branch for v1.7.4+ (Integritee/NEAR-Nightshade/Automata/Fairblock-candidates). APPROVE.

## Verdict
5/5 APPROVE. Ship v1.7.3.
