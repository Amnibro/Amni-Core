# Guardian Council — v1.0.68 Hardware Wallet / Secure Element Libs

**Tier:** 7 hardware-wallet / secure-element shim modules.
**Pre-check:** Zero filename collisions, zero 4-letter prefix collisions across ldgg/trzg/ybkg/scpg/hsmg/tpmg/s5xg. Straight-through ship.

## Approaches

- **Architect:** Standard 3 cap + 2 EQ-pin + 2 bitmap split. The hardware-wallet domain naturally yields cap-style governance for app/sig/key counts, EQ pins for device-model and partition identifiers, bitmaps for slot/PCR allowlists.
- **Sentinel:** Typed `rejected_*` per axis: app_count, model, slot, sig_count, partition, pcr, key_count. No generic counters.
- **Scholar:** Domain mappings — ledger=installed app count cap, trezor=device model pin, yubikey=OTP/PIV/OATH slot bitmap, secp256k1=ECDSA signature count cap, hsm=PKCS#11 partition pin, tpm=PCR allowlist bitmap, se05x=NXP secure-element key count cap.
- **Engineer:** Reuse the proven ternary `(gate) ? (++ok, 1u) : (++rej, 0u)` pattern. Zero heap, fixed structs.
- **Pathfinder:** After this, **v1.0.69 Blockchain / Distributed Ledger Libs** (geth_gw, parity_gw, hyperledger_gw, corda_gw, solana_gw, polkadot_gw, cosmos_gw).

**Decision:** Unanimous. Ship.
