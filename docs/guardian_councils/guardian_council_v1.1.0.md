# Guardian Council — v1.1.0 NFT Marketplaces Libs (MINOR VERSION BUMP)

**Date:** 2026-04-19
**Milestone:** First minor version bump of the `_gw` ceremony era. 9720 → target 9753 (+33).
**Tier:** 7 `_gw` sentinel shims — NFT marketplaces / aggregators.

## Candidates (final)
- x2y2_gw (x2yg) — X2Y2 listing-count cap
- looksrare_gw (lkrg) — LooksRare royalty-receiver equality pin
- magiceden_gw (medg) — Magic Eden marketplace-type bitmap
- tensor_gw (tnrg) — Tensor (Solana) collection-bid cap
- element_gw (elmg) — Element Market order-ID equality pin
- zora_gw (zorg) — Zora mint-kind bitmap
- sudoswap_gw (sdsg) — SudoSwap AMM-pool-count cap

## Collision sweep
Default NFT lineup (blur/opensea/x2y2/looksrare/magiceden/tensor/element) had 2 pre-existing files — `blur_gw` (blrg) and `opensea_gw` (oseg) ALREADY cover those marketplaces from prior tier. Dropped both; substituted in zora_gw + sudoswap_gw (both clean filenames, distinct from reserve/rarible).
Prefix pivots: tnsg→tianshou (RL framework, not tensor), lrsg→librosa (audio lib, not LooksRare), opsg→opentsdb, tsng→tsung, rarg→rarible_marketplace, rsvg→reserve.
Final 7 (x2yg/lkrg/medg/tnrg/elmg/zorg/sdsg) clean on final sweep. Hex pins 0xFEE5u (LooksRare royalty), 0xE1EDu (Element order) — all valid 0-9 A-F only.

## Guardian proposals
- **Architect:** Pattern rotation cap/EQ/bitmap/cap/EQ/bitmap/cap held across the 1.0.x → 1.1.0 boundary. ✓
- **Sentinel:** Category coverage: X2Y2 + LooksRare + Element = ETH royalty marketplaces; Magic Eden + Tensor = Solana; Zora = minting infra; SudoSwap = NFT AMM. Blur + OpenSea pre-existing — combined 9 NFT modules across OS now.
- **Scholar:** v1.1.0 minor bump commemorates 33-tier ceremony run (v1.0.67 → v1.0.99 = 33 consecutive clean +33 tiers). Cadence has held.
- **Engineer:** Expected delta: 9720 → 9753 (+33). Compile via clang `@file` response-file.
- **Pathfinder:** Post-v1.1.0: v1.1.1 Insurance Libs (nexusmutual_gw, coverprotocol_gw, unslashed_gw, insurace_gw, armor_gw, bridge_mutual_gw, tidal_gw).

**Vote:** 5-0 proceed. Milestone tier.
