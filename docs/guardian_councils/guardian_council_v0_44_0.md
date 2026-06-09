# Guardian Council — v0.44.0 "Veil"

**Convened:** 2026-04-19
**Scope:** Add 7 privacy/anonymity daemon modules: tor, i2p, freenet, wireguard_hub, matrix, mls, age_crypto
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "^tor\.|i2p|freenet|wireguard_hub|matrix|mls|age_crypto"
→ 0 collisions (336 headers total; wireguard.h exists but wireguard_hub is distinct)
```

## Proposals

### Architect — BUILD
v0.43.0 Edge produced sensor traffic; v0.44.0 Veil wraps communication in privacy layers. Onion routing (tor), garlic routing (i2p), content-addressable anonymous storage (freenet), mesh VPN hub (wireguard_hub), E2EE messaging (matrix, mls), at-rest age encryption. Complements v0.43.0 Edge: when IoT devices send, they often transit through a privacy layer first.

### Sentinel — BUILD
tor has 3-hop circuit with relay-in-consensus gate (rejected_relay_unknown); i2p has tunnel-pair (in/out) with handshake complete before send; freenet has TTL/HTL decrement with 0-hop reject; wireguard_hub has peer allowed-IPs scope (rejected_not_allowed); matrix has room membership gate (rejected_not_member); mls has epoch number — messages gated by current epoch (rejected_stale_epoch); age_crypto has recipient-identity match on decrypt (rejected_no_recipient).

### Scholar — BUILD
1:1 Linux daemon parity — tor daemon, i2p router, freenet node, wireguard (already present, hub wraps it), matrix-synapse, mls library, age CLI. All have standard Linux packages.

### Engineer — BUILD
Same shape. ~13-16 T() per module × 7 = **~100 new assertions**. Projection: 4158 + 100 ≈ **4258 passes / 0 fails**.

### Pathfinder — BUILD
After Veil, v0.45.0 Blockchain tier (bitcoin, ethereum, solana, cosmos, polkadot, monero, ipfs_cluster) — financial/decentralized-storage layer that Privacy feeds into. Council decides next tick.

## Module manifest
- **tor.c/h** — 16 circuits × 3 relays × relay registry. extend(circ, relay_id) rejects if relay not in consensus.
- **i2p.c/h** — 16 tunnel pairs (inbound+outbound) × handshake flag. send requires both directions handshake=1.
- **freenet.c/h** — 256-slot CHK store × HTL per query. insert/fetch by key; rejected_htl_zero.
- **wireguard_hub.c/h** — 16 peers × 16 allowed-ip prefixes. forward(src, dst) rejects if src not in any peer's allowed list.
- **matrix.c/h** — 16 rooms × 32 members × 32 events. send_event requires user in members (rejected_not_member).
- **mls.c/h** — 16 groups × epoch counter × 32 msgs. commit increments epoch; send_msg gated by (msg.epoch == group.epoch).
- **age_crypto.c/h** — 16 ciphertexts × 8 recipients. decrypt(identity) requires identity in recipient list.

## Target
4158 → ~4258 passes / 0 fails.
