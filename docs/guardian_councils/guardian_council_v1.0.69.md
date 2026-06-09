# Guardian Council — v1.0.69 Blockchain / Distributed Ledger Libs

**Tier:** 7 blockchain / distributed-ledger shim modules.
**Pre-check:** `prtg` owned by prettier_gw — pivot parity `prtg → prig`. Filenames `solana_gw.h`, `cosmos_gw.h`, `polkadot_gw.h` are **new** — full modules `solana.h`, `cosmos.h`, `polkadot.h` exist but use distinct prefixes (`sol`, `cosmos`, `dot`) and serve as full-fat modules; the shim layer is independent. `cosmosdb_gw.h` uses `cdbg` (distinct from our `csmg`). All other prefixes (gthg/hldg/crdg/slng/pdtg/csmg) clear.

## Approaches

- **Architect:** Standard 3 cap + 2 EQ-pin + 2 bitmap split. Shim layer coexists with full modules — different abstraction tiers, no functional overlap. Naming clear: `_gw` suffix marks sentinel shims unambiguously.
- **Sentinel:** Typed `rejected_*` per axis: peer_count, chain_id, channel, node_count, cluster, parachain, ibc_chan_count. No generic counters.
- **Scholar:** Domain mappings — geth=Ethereum peer count cap, parity=chain ID pin (mainnet/ropsten/etc), hyperledger=Fabric channel allowlist, corda=R3 node count cap, solana=cluster pin (mainnet-beta/devnet/testnet), polkadot=parachain ID allowlist, cosmos=IBC channel count cap.
- **Engineer:** Same proven ternary discipline. Zero heap.
- **Pathfinder:** After this, **v1.0.70 Smart Contract Languages / Tooling Libs** (solidity_gw, vyper_gw, rust_anchor_gw, move_gw, cairo_gw, ink_gw, scilla_gw).

**Decision:** Unanimous. Ship.
