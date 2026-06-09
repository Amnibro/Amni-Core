# Guardian Council — v1.0.89 Decentralized Messaging / E2EE Libs

## Scope
Seven sentinel `_gw` shims for decentralized messaging / E2EE protocol families: xmtp_gw, pushprotocol_gw, status_gw, wakunetwork_gw, dialect_gw, signalproto_gw, matrixprotocol_gw.

## Guardians

### Architect — APPROVE
Fixed-size structs, zero heap, uint32_t counters. Single sentinel function per shim matching the tier's cap/EQ/bitmap rotation. Same shape as every tier since v1.0.53.

### Sentinel — APPROVE w/ pivots
Prefix collisions pre-flagged:
- `stsg` taken by `stackstorm_gw` → pivot **status → stug**.
- `sigg` taken by `sigopt_gw` → pivot **signalproto → spog**.
- `spxg` taken by `sphinx_gw` (rejected as alt pivot).
- `signalwire_gw` uses 3-letter `swg` — no conflict with `spog`.
- `matrix.h` exists but uses `amni_matrix_` (not `amni_mtxg_`) — clean.
Filename collisions checked via Glob on `include/amni_core/` — zero hits for any of the 7 target filenames.

### Scholar — APPROVE
- **xmtp**: messaging envelope conversations — cap on conversation_count.
- **pushprotocol**: EPNS/Push — EQ on channel_pin.
- **status**: Status Network mobile client — bitmap on chat_mode_mask.
- **wakunetwork**: Waku (libp2p pubsub fork for messaging) — cap on topic_count.
- **dialect**: Solana-native wallet-to-wallet messaging — EQ on thread_id_pin.
- **signalproto**: Signal Protocol (Double Ratchet) — bitmap on session_type_mask.
- **matrixprotocol**: Matrix federation — cap on room_count.

### Engineer — APPROVE
Pattern rotation holds cleanly: cap / EQ / bitmap / cap / EQ / bitmap / cap = 3×cap×5 + 2×EQ×4 + 2×bitmap×5 = 15+8+10 = **33 assertions** expected. Test target: 9357 → **9390**.

### Pathfinder — APPROVE
After v1.0.89 ships, next tier candidate: **v1.0.90 Decentralized DNS / Naming Libs** (handshake_dns_gw, namecoin_gw, unstoppabledomains_gw, ens_offchain_gw, scpdns_gw, dnslink_gw, openalias_gw) — or pivot toward decentralized marketplace libs per consensus at that iteration.

## Vote
5/5 APPROVE with two pre-flight pivots (status→stug, signalproto→spog). Proceed.
