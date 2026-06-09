# Guardian Council v1.1.3 — Decentralized Storage Libs (2026-04-19)

## Architect
Heavy-collision tier: 6 of 7 default decentralized-storage modules (filecoin/arweave/storj/sia/crust/swarm) already exist. Full substitution required. Final lineup: foreverland (was 4everland, digit-lead pivot), skynet, lighthouse, shadowdrive, holochain, textile, w3storage.

## Sentinel
Prefixes locked: fvlg/skyg/lhsg/shdg/hlcg/txtg/w3sg — all clean on second sweep (flkg→flask collision avoided, alpg→alpa avoided, flcg→falco avoided). Hex pins use 0-9 A-F only: skyg 0x5C4Eu, hlcg 0xA9E7u. Gate shapes: cap/EQ/bitmap/cap/EQ/bitmap/cap.

## Scholar
Foreverland (IPFS-pinning w/ static-site focus) = pin_count_cap. Skynet (Sia-built portal CDN) = portal_id_pin. Lighthouse (perpetual filecoin storage) = plan_type_mask bitmap. Shadow Drive (Solana storage) = volume_count_cap. Holochain (agent-centric distributed) = agent_id_pin 0xA9E7u mnemonic. Textile (threaded DB over IPFS) = thread_type_mask. Web3.Storage (Filecoin-backed) = bucket_count_cap.

## Engineer
Compile path: clang `@file` response-file. Expect 1439+7=1446 srcs. Target: 9819 → 9852 (+33). Warnings-only baseline (weaviate.c:3, wifi.c:89, macro-redefine) carries forward.

## Pathfinder
Post-v1.1.3: v1.1.4 Decentralized Compute Libs (akash_gw, golem_gw, iexec_gw, render_gw, aethir_gw, ankrcompute_gw, livepeer_gw — likely several pre-exist, budget for pivots).

**Vote: 5-0 unanimous. Ship v1.1.3 with 6-of-7 substitutions.**
