# Guardian Council v1.1.2 — On-chain Gaming Infra Libs (2026-04-19)

## Architect
Seven sentinel shims extending the `_gw` kernel lineage for on-chain gaming infrastructure. Fixed-size structs, zero heap, typed `rejected_*` counters. Pattern rotation holds: cap/EQ/bitmap/cap/EQ/bitmap/cap. Prefixes: imxg/waxg/rncg/trdg/mypg/dfrg/dfkg — all clean on first sweep.

## Sentinel
Gate shapes enforce: cap `(v!=0u && v<=cap)`, EQ pin `(v!=0u && v==pin)`, bitmap `(v!=0u && (v & ~mask)==0u)`. Zero is always rejected. All hex pins use 0-9 A-F only: 0xA55Eu (ImmutableX is EQ? No — imxg is cap), waxg EQ = 0x7A5Eu, mypg EQ = 0x7E5Au. Rejection counters typed per-domain for observability.

## Scholar
ImmutableX (L2 NFT minting) = mint_count_cap. WAX (asset IDs) = asset_id_pin. Ronin Chain (Axie L2) = chain_type_mask. TreasureDAO (Magic token) = magic_count_cap. Myria (game-id pin). Dark Forest (planet_type_mask). DFK (DeFi Kingdoms) = hero_count_cap. Hex pins mnemonic: 0x7A5Eu (WAX-E), 0x7E5Au (mYria→MYSA).

## Engineer
Compile path: clang `@file` response-file (mandatory post-v1.0.97). Expect 1432+7=1439 srcs. Target: 9786 → 9819 (+33). Warnings-only baseline (weaviate.c:3, wifi.c:89, sandbox/capabilities macro-redefine) carries forward unchanged.

## Pathfinder
Post-v1.1.2: v1.1.3 Decentralized Storage Libs (filecoin_gw, arweave_gw, storj_gw, sia_gw, crust_gw, swarm_gw, 4everland_gw).

**Vote: 5-0 unanimous. Ship v1.1.2 with imxg/waxg/rncg/trdg/mypg/dfrg/dfkg.**
