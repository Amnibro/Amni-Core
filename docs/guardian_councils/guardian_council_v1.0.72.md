# Guardian Council — v1.0.72 NFT / Token Standards Libs

**Tier:** 7 NFT / token-standards shim modules.
**Pre-check:** Two prefix collisions — `opsg` owned by opentsdb_gw, `sptg` owned by split_gw, `splg` owned by splunk_gw. Pivot opensea `opsg → oseg`, spl_token `sptg → splg → sltg` (two-hop). Filenames clean (opensea_gw.h is net-new beside opensearch_gw.h).

## Approaches

- **Architect:** Standard 3 cap + 2 EQ-pin + 2 bitmap split. Token-standards domain naturally yields cap-style governance for holder/mint/bid counts, EQ pins for individual token IDs and candy machine identifiers, bitmaps for token-type and collection allowlists.
- **Sentinel:** Typed `rejected_*` per axis: holder_count, token_id, token_type, mint_count, candy_machine, collection, bid_count. No generic counters.
- **Scholar:** Domain mappings — erc20=fungible holder count cap, erc721=non-fungible token ID pin, erc1155=multi-token type bitmap, spl_token=Solana mint count cap, metaplex=Candy Machine v3 pin, opensea=collection allowlist bitmap, blur=open-bid count cap.
- **Engineer:** Same proven ternary discipline. Zero heap.
- **Pathfinder:** After this, **v1.0.73 Bridge / Cross-chain Libs** (wormhole_gw, layerzero_gw, axelar_gw, hop_gw, synapse_gw, multichain_gw, stargate_gw).

**Decision:** Unanimous. Ship.
