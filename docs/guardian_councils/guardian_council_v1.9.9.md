# Guardian Council — v1.9.9 DeFi-Insurance Sentinel Tier (closes 1.9.x)

**Lineup (cap-EQ-bitmap-cap-EQ-bitmap-cap):**
1. sherlock_cover_gw (shck, cap) — Sherlock cover-pool cap
2. opium_insure_gw (opis, EQ 0x0B1Au) — Opium Insurance pin
3. risk_harbor_shield_gw (rhsh, bitmap) — Risk Harbor shield bitmap
4. solace_policy_gw (slpl, cap) — Solace policy-coverage cap
5. bumper_protect_gw (bmpr, EQ 0xBE4Du) — Bumper price-protection pin
6. nayms_insure_gw (nymn, bitmap) — Nayms syndicate bitmap
7. etherisc_policy_gw (etip, cap) — Etherisc parametric-policy cap

**Architect:** Gaming-Web3 saturated (axie/decentraland/gala/illuvium/immutable_zkevm/immutablex/oasys_game/ronin_axie/ronin_chain/stepn/thesandbox). Pivoted to DeFi-Insurance — nexus/neptune/insurace/tidal/unslashed shipped but seven distinct venues still open. Final 1.9.x close-out.
**Sentinel:** Prefix scan clean: shck/opis/rhsh/slpl/bmpr/nymn/etip all unused. Hex pins 0x0B1Au and 0xBE4Du unique vs prior tiers.
**Scholar:** Cover pools (Sherlock), counterparty-hedge (Opium), stablecoin-shield (Risk Harbor), policy-coverage (Solace), price-protection (Bumper), Lloyds-of-London syndicate (Nayms), parametric-payout (Etherisc) — seven distinct insurance primitives.
**Engineer:** Same shim. Typed rejection counters: rejected_cover_shck / rejected_insure_opis / rejected_shield_rhsh / rejected_policy_slpl / rejected_protect_bmpr / rejected_insure_nymn / rejected_policy_etip. Note opis/nymn share "insure" term + slpl/etip share "policy" term — counter suffixes (_opis / _nymn / _slpl / _etip) keep field names distinct across structs.
**Pathfinder:** Majority GREEN. Ship. Closes 1.9.x minor line; next tier opens 2.0.x.
