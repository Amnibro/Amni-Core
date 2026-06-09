# Guardian Council — v1.0.91 Decentralized Marketplace / eCommerce Libs

## Scope
Seven sentinel `_gw` shims for decentralized marketplace / eCommerce platforms: openbazaar_gw, origamiprotocol_gw, particl_gw, syscoin_marketplace_gw, boson_gw, kleros_escrow_gw, rarible_marketplace_gw.

## Guardians

### Architect — APPROVE
Fixed-size struct, zero heap, typed rejected counter, single gate function. Same shape as 38-tier ceremony lineage.

### Sentinel — APPROVE w/ pivot
Pre-flight sweep: one prefix collision. **ptcg** taken by `pytorch_gw` → pivot **particl → ptlg**. `particles.h` filename exists but uses `AMNI_PARTICLE_*` namespace (not `amni_ptlg_`) — no clash. All other prefixes (obzg, orpg, sysg, bosg, kleg, rarg) and filenames clean. Hex pins 0x01B1u (origami market_id) and 0xB05Fu (boson voucher) both digit+A-F only.

### Scholar — APPROVE
- **openbazaar**: first P2P decentralized marketplace (Bitcoin, IPFS) — cap on listing_count.
- **origamiprotocol**: decentralized prediction/origami markets — EQ on market_id_pin.
- **particl**: privacy-preserving P2P marketplace (RingCT + MAD escrow) — bitmap on shield_type_mask.
- **syscoin_marketplace**: Syscoin native SYS-token marketplace — cap on offer_count.
- **boson**: Boson Protocol — tokenized physical-goods commerce vouchers — EQ on voucher_pin.
- **kleros_escrow**: Kleros dispute-resolution / escrow layer — bitmap on dispute_type_mask.
- **rarible_marketplace**: Rarible RARI-governed NFT marketplace orders — cap on order_count.

### Engineer — APPROVE
Rotation holds: cap / EQ / bitmap / cap / EQ / bitmap / cap = 15 + 8 + 10 = **33 assertions**. Target: 9423 → **9456**.

### Pathfinder — APPROVE
After v1.0.91 ships, next tier candidate: **v1.0.92 Decentralized Gaming / GameFi Libs** (axie_gw, decentraland_gw, sandbox_gw, gala_gw, illuvium_gw, stepn_gw, enjin_gw) — or pivot toward DAO-governance tooling.

## Vote
5/5 APPROVE with one pivot (particl ptcg→ptlg). Proceed.
