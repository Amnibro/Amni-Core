# Guardian Council — v1.0.71 DEX / DeFi Protocol Libs

**Tier:** 7 DEX / DeFi protocol shim modules.
**Pre-check:** `unsg` owned by unsloth_gw — pivot uniswap `unsg → unwg`. Filenames clean. Other 6 prefixes (sshg/crvg/blcg/pcsg/rydg/aaeg) clear.

## Approaches

- **Architect:** Standard 3 cap + 2 EQ-pin + 2 bitmap split. DeFi domain naturally yields cap-style governance for pool/weight/reserve counts, EQ pins for masterchef and syrup-pool identifiers, bitmaps for gauge and AMM allowlists.
- **Sentinel:** Typed `rejected_*` per axis: pool_count, chef, gauge, weight_count, syrup, amm, reserve_count. No generic counters.
- **Scholar:** Domain mappings — uniswap=v3 pool count cap, sushiswap=MasterChef contract pin, curve=gauge allowlist bitmap, balancer=weighted-pool weight slot count cap, pancakeswap=syrup pool pin, raydium=Solana AMM bitmap, aave=lending reserve count cap.
- **Engineer:** Same proven ternary discipline. Zero heap.
- **Pathfinder:** After this, **v1.0.72 NFT / Token Standards Libs** (erc20_gw, erc721_gw, erc1155_gw, spl_token_gw, metaplex_gw, opensea_gw, blur_gw).

**Decision:** Unanimous. Ship.
