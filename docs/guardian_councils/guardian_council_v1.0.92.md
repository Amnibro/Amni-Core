# Guardian Council — v1.0.92 Decentralized Gaming / GameFi Libs

## Scope
Seven sentinel `_gw` shims for decentralized gaming / GameFi platforms: axie_gw, decentraland_gw, thesandbox_gw, gala_gw, illuvium_gw, stepn_gw, enjin_gw.

## Guardians

### Architect — APPROVE
Same fixed-size single-function shim shape as 39 prior tiers.

### Sentinel — APPROVE w/ pivots
Pre-flight sweep caught two issues:
- **stpg** taken by `stackpath_gw` → pivot **stepn → stng**.
- `sandbox.h` exists as OS sandbox/capability concept → renamed file **sandbox_gw → thesandbox_gw** + prefix **sbxg → tsbg** to avoid conceptual collision with OS sandbox namespace (even though strict prefix `sbxg` was free — filename clarity matters).
All remaining prefixes (axig, dclg, galg, ilvg, enjg) and both pivot prefixes (stng, tsbg) clean. Hex pins 0xDC1Au (decentraland parcel) and 0x1DEAu (illuvium region) digit+A-F only.

### Scholar — APPROVE
- **axie**: Axie Infinity breeding/battler economy — cap on axie_count.
- **decentraland**: MANA-powered virtual world parcels — EQ on parcel_id_pin.
- **thesandbox**: The Sandbox UGC metaverse assets — bitmap on asset_type_mask.
- **gala**: GALA ecosystem node operator — cap on node_count.
- **illuvium**: Illuvium auto-battler regions — EQ on region_id_pin.
- **stepn**: STEPN move-to-earn sneakers — bitmap on sneaker_type_mask.
- **enjin**: Enjin ENJ-backed NFT mints — cap on mint_count.

### Engineer — APPROVE
Rotation: cap / EQ / bitmap / cap / EQ / bitmap / cap = **33 assertions**. Target: 9456 → **9489**.

### Pathfinder — APPROVE
After v1.0.92 ships, next tier: **v1.0.93 DAO / Governance Tooling** (aragon_gw, snapshot_gw, tally_gw, boardroom_gw, daohaus_gw, colony_gw, safeappsdk_gw) — or metaverse infra alt.

## Vote
5/5 APPROVE with two pivots (stepn stpg→stng, sandbox file/prefix rename to thesandbox/tsbg). Proceed.
