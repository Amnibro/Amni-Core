# Guardian Council — v1.0.90 Decentralized DNS / Naming Libs

## Scope
Seven sentinel `_gw` shims for decentralized DNS / naming systems: handshake_dns_gw, namecoin_gw, emercoin_gw, diode_gw, openalias_gw, dnslink_gw, peername_gw.

## Guardians

### Architect — APPROVE
Pattern continues: fixed-size struct, zero heap, uint32_t init/action/typed-rejected counter. No deviation from 37-tier ceremony lineage.

### Sentinel — APPROVE
Pre-flight collision sweep: all 7 prefixes clean in `include/`. No filename collisions (glob on all 7 + alternates empty). Intentional substitutions out of the initial Pathfinder list: **unstoppabledomains_gw** omitted (overlaps v1.0.84 `unstoppable_gw/udng` from DID tier), **ens_offchain_gw** omitted (overlaps v1.0.84 `ens_gw/ensr`), **scpdns_gw** replaced with concrete decentralized-DNS projects (diode, emercoin, dnslink, peername). Final prefix `pnmg` chosen for peername over `prng` (avoids PRNG connotation). All hex pins (0xA3E1u, 0x0A11u) use digits + A-F only.

### Scholar — APPROVE
- **handshake_dns**: Handshake root-zone alt-root naming — cap on root_zone_count.
- **namecoin**: first decentralized DNS blockchain (2011) — EQ on namespace_id_pin.
- **emercoin**: NVS-backed naming + EMC blockchain — bitmap on nvs_slot_mask.
- **diode**: Diode P2P overlay for encrypted device-to-device naming — cap on peer_count.
- **openalias**: Monero's DNSSEC + TXT-record wallet naming — EQ on txt_record_pin.
- **dnslink**: IPFS/IPNS-to-DNS bridge via TXT records — bitmap on record_type_mask.
- **peername**: peer-to-peer distributed naming (PeerName/Dat equivalent) — cap on alias_count.

### Engineer — APPROVE
Rotation holds: cap / EQ / bitmap / cap / EQ / bitmap / cap = 15 + 8 + 10 = **33 assertions**. Target: 9390 → **9423**.

### Pathfinder — APPROVE
After v1.0.90 ships, next tier candidate: **v1.0.91 Decentralized Marketplace / eCommerce Libs** (openbazaar_gw, origamiprotocol_gw, particl_gw, syscoin_marketplace_gw, boson_gw, kleros_escrow_gw, rarible_marketplace_gw) — or pivot toward decentralized job / talent networks as alt.

## Vote
5/5 APPROVE with zero pivots. Proceed.
