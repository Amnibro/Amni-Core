# AES-128-GCM TLS cipher — plan (next rung)

## Why
Our TLS 1.3 ClientHello offers ONLY `TLS_CHACHA20_POLY1305_SHA256` (0x1303). Cloudflare-fronted
hosts (example.com, jsonplaceholder) negotiate it fine, but stricter hosts (verified live:
`api.github.com`) reject a ChaCha20-only ClientHello and need `TLS_AES_128_GCM_SHA256` (0x1301).

## Honest finding
The in-tree `amni_aes256_ctr` (src/kernel/crypto.c) is a **SHA-256-based keystream simulation**, not
real AES (its own comment says so). It is NOT interoperable with real servers. So adding AES-GCM
means implementing **real AES-128 + GHASH + GCM** from scratch — a genuine crypto rung, to be done
right (NIST-vector verified), not faked.

## Plan
1. **AES-128 block cipher (FIPS-197)** — S-box, key expansion (11 round keys), SubBytes/ShiftRows/
   MixColumns/AddRoundKey, 10 rounds. New `src/kernel/aesgcm.c` + `include/amni_core/aesgcm.h`.
   Host-test vs the FIPS-197 known-answer (key 000102..0f, pt 00112233..ff -> ct 69c4e0d86a7b0430...).
2. **GHASH** — GF(2^128) multiply (bit-reflected, R=0xe1...). Host-test vs the GCM spec H/X vectors.
3. **GCM mode** — J0 = IV||0^31||1 (96-bit IV); GCTR for encrypt; tag = GHASH(AAD,C) XOR E(K,J0).
   Host-test vs NIST/McGrew GCM Test Case 2 (CT 0388dace..., Tag ab6e47d4...) and Test Case 3
   (Key feffe992..., IV cafebabe..., Tag 4d5c2af3...).
4. **TLS record-layer wiring** — `amni_tls_wrap`/`amni_tls_unwrap` branch on `ctx->cipher_suite`:
   ChaCha20-Poly1305 (existing) vs AES-128-GCM (key=16B, iv=12B, tag=16B, nonce = iv XOR seq).
   Fix the traffic-key derivation length per cipher (ChaCha=32B key, AES-128=16B key).
5. **ClientHello** — add 0x1301 to the cipher_suites list (offer both; server picks). The negotiated
   `cipher_suite` from ServerHello already drives `amni_tls_set_traffic_keys`.
6. **Verify** — local Python TLS echo restricted to `TLS_AES_128_GCM_SHA256` -> our client negotiates
   AES-GCM end-to-end; then `api.github.com/zen` over real AES-GCM by name.

## Status
DONE (v2.93.0): src/kernel/aesgcm.c implements real AES-128 + GHASH + GCM, host-tested bit-exact vs
FIPS-197 + GCM TC2/TC3/TC4 + tamper (tests/test_aesgcm.c). Wired into TLS (ClientHello offers
0x1301+0x1303; wrap/unwrap + set_traffic_keys branch on cipher_suite). Verified live: jshttps
fetched 3868 bytes through an openssl s_server restricted to TLS_AES_128_GCM_SHA256 (proves the
record path); public hosts still work; all ChaCha tests green.

RESOLVED (v2.94.0): api.github.com works! The "gap" was NEVER the cipher/ALPN/group -- openssl
s_client mimicking our exact profile (x25519+AES-128-GCM) negotiates GitHub cleanly with no HRR.
The real bug was net_send not reclaiming SNP TX buffers (TX ring filled after ~2 connections,
breaking the 3rd). Fixed with net_tx_reclaim (get_status). AES-128-GCM (v2.93) is what unlocked
GitHub. Verified: jsapi.js fetches GitHub + example.com + jsonplaceholder all 200 in one run.

