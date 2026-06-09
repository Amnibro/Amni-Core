# Guardian Council — v1.0.88 Decentralized Privacy / Mixnet Libs

**Scope:** Ship 7 privacy/mixnet sentinel shims: tor_gw, i2p_gw, nym_gw, hopr_gw, mysterium_gw, orchid_gw, sentinelvpn_gw (Sentinel VPN). Expect 9324 → 9357 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: tor (torg cap circuit-count), i2p (i2pg EQ tunnel-id-pin), nym (nymg bitmap mixnet-tier-mask), hopr (hprg cap hop-count), mysterium (mstg EQ provider-pin), orchid (orcg bitmap bandwidth-type-mask), sentinelvpn (snvg cap vpn-node-count).

## Sentinel
One pivot: **sentinel** — `sentinel_gw.h` taken by HashiCorp Sentinel policy evaluator + `sntg` prefix taken. Rename file to **sentinelvpn_gw** with prefix **snvg**. Hex pins: i2p 0x12DEu (I2P, P not hex, use arbitrary), mysterium 0xBA50u (mystery-safe). Masks default 0xFFu.

## Scholar
All seven are real privacy/mixnet networks. Tor (onion circuits), I2P (garlic-routed tunnels), Nym (incentivized mixnet with tiers), HOPR (multi-hop paid relays), Mysterium (P2P VPN providers), Orchid (bandwidth-tier market), Sentinel (decentralized VPN DAO).

## Engineer
Same ceremony. 14 .h/.c pairs, 7 Makefile appends, 7 test_kernel fns + invocations.

## Pathfinder
After this, **v1.0.89 Decentralized Messaging / E2EE Libs** (xmtp_gw, pushprotocol_gw, status_gw, wakunetwork_gw, dialect_gw, signalproto_gw, matrixprotocol_gw).

**Verdict: Unanimous. Ship v1.0.88.**
