# Guardian Council v1.1.7 — Decentralized Domain Libs (2026-04-19)

## Architect
Light-collision tier: namecoin pre-existed, handshake_dns adjacent (kept handshake_gw since distinct filename). Final lineup: handshake + freename (namecoin pivot) + bonfida + spaceid + tnsdomains + stargaze_names + dotbit. Prefixes hskg/frng/bfdg/spig/tndg/sgzg/dbtg — all clean. One prefix pivot: tnsg→tianshou (use tndg), sgng→singularitynet (use sgzg).

## Sentinel
Gate shapes: cap/EQ/bitmap/cap/EQ/bitmap/cap. Zero always rejected. Hex pins 0-9 A-F only: frng 0xFA7Eu (FAte), tndg 0x7D05u (TDNS).

## Scholar
Handshake (HNS top-level naming) = name_count_cap. Freename (multi-chain TLD registry) = tld_id_pin. Bonfida (Solana Name Service) = sns_type_mask. SpaceID (multi-chain universal name service) = did_count_cap. TNSDomains (Ton Name Service) = hns_id_pin. Stargaze Names (Cosmos .stars) = subdomain_type_mask. DotBit (.bit registry) = bit_count_cap.

## Engineer
Compile: clang `@file` response-file (1467+7=1474 srcs). Target: 9951 → 9984 (+33). **Next tier v1.1.8 crosses 10,000 passes** (9984 + 33 = 10017). Warnings baseline unchanged.

## Pathfinder
Post-v1.1.7: v1.1.8 Decentralized Oracle Libs (api3_gw, pyth_gw, redstone_gw, tellor_gw, nest_oracle_gw, diadata_gw, supraoracles_gw) — the **10k milestone tier**.

**Vote: 5-0 unanimous. Ship v1.1.7 with namecoin→freename pivot + 2 prefix pivots.**
