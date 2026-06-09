# Guardian Council v1.1.6 — Decentralized Identity Libs (2026-04-19)

## Architect
5-of-7 default identity modules (ens/unstoppable/polygonid/spruce/ceramic) pre-existed. Backup substitution lineup: civic + worldcoin + brightid + humanode + idena + rarimo + galxe. Prefixes cvcg/wldg/brdg/hmng/idng/rrmg/gxeg — all clean.

## Sentinel
Gate shapes: cap/EQ/bitmap/cap/EQ/bitmap/cap. Zero always rejected. Hex pins 0-9 A-F only: wldg 0x04B5u (ORB5), idng 0xF11Au (FLIP-A). Prefix dodges: crmg→ceramic, sprg→spark, ensg→enas, pidg→ping_identity, vrmg→veramo.

## Scholar
Civic (KYC credentials) = credential_count_cap. Worldcoin (biometric orb) = orb_id_pin. BrightID (social graph) = context_type_mask. Humanode (biometric node) = biometric_count_cap. Idena (flip-based proof-of-personhood) = flip_id_pin. Rarimo (ZK identity router) = proof_type_mask. Galxe (on-chain credentials) = campaign_count_cap.

## Engineer
Compile: clang `@file` response-file (1460+7=1467 srcs). Target: 9918 → 9951 (+33). Warnings baseline unchanged.

## Pathfinder
Post-v1.1.6: v1.1.7 Decentralized Domain Libs (handshake_gw, namecoin_gw, bonfida_gw, spaceid_gw, tnsdomains_gw, stargaze_names_gw, dotbit_gw).

**Vote: 5-0 unanimous. Ship v1.1.6 with 5-of-7 substitutions.**
