# Guardian Council — v0.45.0 "Chain"
Date: 2026-04-19
Tier: Blockchain / distributed-ledger settlement layer beneath Veil.
Modules (7): bitcoin, ethereum, solana, cosmos, polkadot, monero, ipfs_cluster

## Architect
BUILD. Each chain gets a single `.h/.c` pair with fixed-size arrays. UTXO sets, account states, slot-leaders, IBC channels, parachain slots, key-image sets, pin-replication tables — all bounded, no heap. Mirrors the v0.44 "Veil" symmetry but shifts from privacy-of-transit to settlement-of-state.

## Sentinel
BUILD. Seven distinct rejection-counter flavors:
- bitcoin: rejected_double_spend (UTXO consumption)
- ethereum: rejected_out_of_gas (gas budget debit)
- solana: rejected_not_leader (slot-leader rotation)
- cosmos: rejected_no_channel (IBC channel handshake gate)
- polkadot: rejected_no_slot (parachain slot auction)
- monero: rejected_key_image_seen (ring-sig double-spend set)
- ipfs_cluster: rejected_underreplicated (pin replication factor)

## Scholar
BUILD. Names align with industry canon — bitcoind, geth, solana-validator, gaiad, polkadot, monerod, ipfs-cluster-service. Tier sits naturally below v0.44 Veil: trustless settlement complements anonymous transport.

## Engineer
BUILD. Cap counts to keep memory tight: bitcoin 256 UTXO, ethereum 64 accounts × gas budget, solana 32 slots × 16 leaders, cosmos 16 channels × 32 packets, polkadot 16 slots × 32 paras, monero 256 key images × 16 txs, ipfs_cluster 64 pins × replication=3. Total static footprint estimated ~6KB.

## Pathfinder
BUILD. Projection: 4209 → ~4280 passes / 0 fails. Per-module: bitcoin 9, ethereum 8, solana 8, cosmos 8, polkadot 7, monero 9, ipfs_cluster 8 = 57 new T() assertions.

## Verdict: 5-0 BUILD
