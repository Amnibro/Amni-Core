# Guardian Council v1.1.5 — Decentralized Social Libs (2026-04-19)

## Architect
6-of-7 default social modules (lens/farcaster/mastodon/nostr/bluesky/deso) pre-existed. Full substitution lineup: orbit_social + mirror + akasha + audius + misskey + torum + yup. Prefixes orbg/mrrg/akag/audg/msyg/trmg/yupg — all clean after 3-hop pivot.

## Sentinel
Gate shapes: cap/EQ/bitmap/cap/EQ/bitmap/cap. Zero always rejected. Hex pins 0-9 A-F only: mrrg 0x4E55u (ESSay), msyg 0x5E1Au. Prefix dodges: mstg→mysterium, nstg→nostr, mndg→mindspore, subg→sysbench, ssbg→sysbench (second hit), stmg→steemit, plmg→polymarket, sesg→amazon_ses, dcrg→decord.

## Scholar
Orbit Social (community networks) = community_count_cap. Mirror (web3 publishing) = essay_id_pin. Akasha (Ethereum-backed ActivityPub) = feed_type_mask. Audius (music-social) = track_count_cap. Misskey (Fediverse server) = instance_id_pin. Torum (crypto social) = guild_type_mask. Yup (portable reputation) = post_count_cap.

## Engineer
Compile: clang `@file` response-file (1453+7=1460 srcs). Target: 9885 → 9918 (+33). Warnings baseline unchanged.

## Pathfinder
Post-v1.1.5: v1.1.6 Decentralized Identity Libs (ens_gw, unstoppabledomains_gw, civic_gw, polygonid_gw, worldcoin_gw, spruce_gw, ceramic_gw). Several likely pre-existing.

**Vote: 5-0 unanimous. Ship v1.1.5 with 6-of-7 substitutions.**
