# Guardian Council — v1.9.5 Options-Protocol Sentinel Tier

**Lineup (cap-EQ-bitmap-cap-EQ-bitmap-cap):**
1. lyra_option_gw (lrop, cap) — Lyra AMM option open-interest cap
2. premia_call_gw (prmc, EQ 0xCA11u) — Premia call-pool pin
3. dopex_ssov_gw (dpsv, bitmap) — Dopex SSOV strike bitmap
4. rysk_finance_gw (rysk, cap) — Rysk Finance delta-neutral cap
5. thetanuts_vault_gw (thnv, EQ 0x7E7Au) — Thetanuts vault pin
6. opyn_squeeth_gw (opsq, bitmap) — Opyn Squeeth power-perp bitmap
7. panoptic_perp_gw (pnpp, cap) — Panoptic perpetual-option cap

**Architect:** Fresh Options-Protocol corridor after Perp-DEX-Extended close-out. Clean seven, no saturation — aevo/ribbon already shipped but their bases don't overlap these seven.
**Sentinel:** Prefix scan clean: lrop/prmc/dpsv/rysk/thnv/opsq/pnpp all unused. Hex pins 0xCA11u (call) and 0x7E7Au distinct from prior tiers.
**Scholar:** Options derivatives round out DeFi coverage — covered-call vaults, structured products, power perps, and perpetual options all distinct mechanisms.
**Engineer:** Same shim shape — init/gate/counter. Typed rejection counters: rejected_option_lrop / rejected_call_prmc / rejected_ssov_dpsv / rejected_finance_rysk / rejected_vault_thnv / rejected_squeeth_opsq / rejected_perp_pnpp.
**Pathfinder:** Majority GREEN. Ship.
