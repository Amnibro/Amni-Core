# Guardian Council v1.5.0 — AI-Inference-Marketplaces Tier (Minor Bump)

**Date**: 2026-04-19
**Target**: 11040 → 11073 (+33)
**Rotation**: cap / EQ / bitmap / cap / EQ / bitmap / cap

## Lineup

1. `akash_gpu_gw` — `akgp` — cap — gpu_lease_count_cap
2. `render_network_rendering_gw` — `rnrd` — EQ 0xAE1Du — render_job_id_pin
3. `gensyn_trainer_gw` — `gstr` — bitmap — trainer_role_mask
4. `together_ai_compute_gw` — `tgac` — cap — compute_slot_count_cap
5. `bittensor_subnet_gw` — `btsn` — EQ 0xB15Eu — subnet_uid_pin
6. `ritual_compute_gw` — `rtcp` — bitmap — compute_tier_mask
7. `io_net_worker_gw` — `iowk` — cap — worker_count_cap

## Council

**Architect**: Dodge pre-existing akhg/akch/akag/rndg/gsng/bttg/ionw/rtlg via variant filenames with fresh prefixes.

**Sentinel**: Typed rejection counters `rejected_<term>_<prefix>` preserve distinctness.

**Scholar**: Hex pins 0xAE1Du / 0xB15Eu use 0-9 A-F only — compile-safe.

**Engineer**: Pattern rotation intact. Counter totals: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

**Pathfinder**: Next tier v1.5.1 → DeSci-Toolkits (vita_dao_ip_nft, athena_desci_ledger, molecule_ipt, desci_nodes_commons, bio_protocol_biodao, genomes_io_dna, opscientia_publication).

**Verdict**: 5/5 proceed. v1.5.0 crosses the minor-bump threshold — fiftieth sentinel tier shipped.
