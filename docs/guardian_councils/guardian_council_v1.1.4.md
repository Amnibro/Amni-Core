# Guardian Council v1.1.4 — Decentralized Compute Libs (2026-04-19)

## Architect
5-of-7 default compute modules (akash/golem/iexec/render/livepeer) pre-existed; also bittensor/gensyn/flux already shipped. Backup substitution lineup: aethir + ankrcompute + phala + nosana + cartesi + theta + shinkai. Prefixes aetg/ancg/phlg/nosg/ctsg/thtg/shkg — all clean.

## Sentinel
Gate shapes: cap/EQ/bitmap/cap/EQ/bitmap/cap. Zero always rejected. Hex pins 0-9 A-F only: ancg 0xA9C0u (ANkr Compute + 0), ctsg 0xC7E5u (CarTEsi 5). Typed rejection counters.

## Scholar
Aethir (decentralized GPU cloud) = gpu_count_cap. AnkrCompute (ANKR compute marketplace) = node_id_pin. Phala (TEE workers) = worker_role_mask. Nosana (Solana CI/ML compute) = job_count_cap. Cartesi (rollup VM) = rollup_id_pin. Theta (edge/video compute) = relay_type_mask. Shinkai (AI-agent runtime) = skill_count_cap.

## Engineer
Compile: clang `@file` response-file (1446+7=1453 srcs). Target: 9852 → 9885 (+33). Warnings-only baseline unchanged.

## Pathfinder
Post-v1.1.4: v1.1.5 Decentralized Social Libs (lens_protocol_gw, farcaster_gw, mastodon_gw, nostr_gw, bluesky_gw, orbit_social_gw, deso_gw).

**Vote: 5-0 unanimous. Ship v1.1.4 with 5-of-7 substitutions.**
