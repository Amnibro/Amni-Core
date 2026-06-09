# Guardian Council — v1.0.70 Smart Contract Languages / Tooling Libs

**Tier:** 7 smart-contract language / tooling shim modules.
**Pre-check:** `sclg` owned by sycl_gw — pivot scilla `sclg → scig`. Filenames clean. Other 6 prefixes (sldg/vprg/racg/movg/crog/inkg) clear.

## Approaches

- **Architect:** Standard 3 cap + 2 EQ-pin + 2 bitmap split. Smart-contract domain naturally yields cap-style governance for contract/module/transition counts, EQ pins for compiler version and prover identifiers, bitmaps for instruction/trait allowlists.
- **Sentinel:** Typed `rejected_*` per axis: contract_count, version, instruction, module_count, prover, trait, transition_count. No generic counters.
- **Scholar:** Domain mappings — solidity=Ethereum contract count cap, vyper=Vyper compiler version pin, rust_anchor=Anchor (Solana Rust SC) instruction discriminator allowlist, move=Aptos/Sui Move module count cap, cairo=StarkNet Cairo prover pin, ink=Substrate Ink! trait bitmap, scilla=Zilliqa Scilla transition count cap.
- **Engineer:** Same proven ternary discipline. Zero heap.
- **Pathfinder:** After this, **v1.0.71 DEX / DeFi Protocol Libs** (uniswap_gw, sushiswap_gw, curve_gw, balancer_gw, pancakeswap_gw, raydium_gw, aave_gw).

**Decision:** Unanimous. Ship.
