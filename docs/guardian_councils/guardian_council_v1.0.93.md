# Guardian Council — v1.0.93 DAO / Governance Tooling Libs

## Scope
Seven sentinel `_gw` shims for DAO / governance tooling: aragon_gw, snapshot_gw, tally_gw, boardroom_gw, daohaus_gw, colony_gw, safeappsdk_gw.

## Guardians

### Architect — APPROVE
Same fixed-size struct, typed rejected counter, single-function shim shape as 40 prior tiers.

### Sentinel — APPROVE w/ two pivots
Pre-flight collision sweep surfaced:
- **argg** taken by `argparse_gw` → pivoted **aragon → arag**.
- **safg** taken by existing `safe_gw` (Gnosis Safe from wallet tier) → pivoted **safeappsdk → sasg**.
- First-try alt `arng` also taken (argent_gw v1.0.80), so chose `arag` after verifying clean.
- `snapshot.h` exists as OS snapshot primitive using `AMNI_SNAPSHOT_*` namespace — `snapshot_gw.h` filename + `snsg` prefix are both clean and disambiguated.
All other prefixes (tlyg, brmg, dhsg, clyg) and filenames clean. Hex pins 0x5A05u (snapshot proposal) and 0xD40Au (daohaus moloch) digit+A-F only.

### Scholar — APPROVE
- **aragon**: Aragon DAO framework org registry — cap on org_count.
- **snapshot**: Snapshot.org off-chain DAO voting — EQ on proposal_id_pin.
- **tally**: Tally on-chain governance portal — bitmap on vote_type_mask.
- **boardroom**: Boardroom governance aggregator — cap on member_count.
- **daohaus**: DAOhaus MolochDAO v2/v3 summoner — EQ on moloch_id_pin.
- **colony**: Colony.io reputation-weighted governance — bitmap on role_mask.
- **safeappsdk**: Gnosis Safe Apps SDK — cap on app_count.

### Engineer — APPROVE
Rotation: cap / EQ / bitmap / cap / EQ / bitmap / cap = **33 assertions**. Target: 9489 → **9522**.

### Pathfinder — APPROVE
After v1.0.93 ships, next tier candidate: **v1.0.94 Prediction Market Libs** (polymarket_gw, augur_gw, omen_gw, azuro_gw, zeitgeist_gw, gnosis_futarchy_gw, manifold_gw) — or governance-token distribution tooling.

## Vote
5/5 APPROVE with two pivots (aragon argg→arag, safeappsdk safg→sasg). Proceed.
