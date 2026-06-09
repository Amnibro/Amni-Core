# Guardian Council — v1.9.7 NFT-Marketplace-Extended Sentinel Tier

**Lineup (cap-EQ-bitmap-cap-EQ-bitmap-cap):**
1. magic_eden_list_gw (mgel, cap) — Magic Eden listing cap
2. looks_rare_bid_gw (lkrb, EQ 0x10B1u) — LooksRare bid pin
3. blur_blend_gw (brbn, bitmap) — Blur Blend lending bitmap
4. rodeo_mint_gw (rdmn, cap) — Rodeo mint throughput cap
5. foundation_reserve_gw (fdrs, EQ 0xFD5Eu) — Foundation reserve pin
6. nftx_vault_gw (nfxv, bitmap) — NFTX vault-type bitmap
7. seaport_order_gw (sprt, cap) — OpenSea Seaport order cap

**Architect:** NFT bases heavily shipped (blur/opensea/magic_eden-free/looks_rare-free/x2y2/sudoswap/tensor/reservoir/manifold/rarible/zora). Three qualifier pivots this tier: opensea→seaport_order (ossp collided with oasis_sapphire), zora taken → rodeo_mint, blur→blur_blend.
**Sentinel:** Prefix scan clean: mgel/lkrb/brbn/rdmn/fdrs/nfxv/sprt all unused. Hex pins 0x10B1u (LOOKS-like) and 0xFD5Eu unique across all prior tiers.
**Scholar:** Seven marketplaces span the NFT-trade surface: Solana-native list (Magic Eden), EVM bids (LooksRare), NFT-lending (Blur Blend), mint-throughput (Rodeo), reserve-auctions (Foundation), vault-LP (NFTX), order-execution (Seaport).
**Engineer:** Same shim. Typed rejection counters: rejected_list_mgel / rejected_bid_lkrb / rejected_blend_brbn / rejected_mint_rdmn / rejected_reserve_fdrs / rejected_vault_nfxv / rejected_order_sprt.
**Pathfinder:** Majority GREEN. Ship.
