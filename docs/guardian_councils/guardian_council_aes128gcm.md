# Guardian Council — v2.93.0: REAL AES-128-GCM (FIPS-197 + GCM) wired into TLS

The in-tree "AES" was a SHA-256 simulation (v2.92 finding). Replace it with real, bit-exact
AES-128-GCM so the TLS stack speaks a second AEAD and stricter hosts can be reached.

## Question
Can we implement interop-grade AES-128-GCM from scratch and prove it, then wire it into the TLS
record layer without breaking the working ChaCha20 path?

## Guardians

- **Architect** — new self-contained `src/kernel/aesgcm.c`: real AES-128 (FIPS-197: S-box, key
  expansion, SubBytes/ShiftRows/MixColumns/AddRoundKey, 10 rounds) + GHASH (GF(2^128) bit-reflected,
  R=0xe1) + GCM (J0=IV||0^31||1, GCTR, tag=GHASH XOR E(K,J0)). TLS wraps/unwraps branch on
  `ctx->cipher_suite`. VOTE: standalone module, minimal TLS surface change.

- **Sentinel** — bit-exact or it's GIBBERISH (the lossless rule applies to crypto). HOST-TEST vs
  KNOWN-ANSWER vectors BEFORE any live use: FIPS-197 AES-128 block KAT + NIST/McGrew GCM TC2/TC3/TC4
  (incl. AAD) + tamper-rejection. Keep ALL existing ChaCha TLS tests GREEN. boot_smoke stays green.
  VOTE: vectors-first, no live test until vectors pass.

- **Scholar** — prove the TLS record path independently of host quirks: an openssl s_server
  restricted to `-ciphersuites TLS_AES_128_GCM_SHA256` forces our client (which now offers both) to
  negotiate AES-GCM end-to-end. If jshttps fetches bytes through it, the AES-GCM record path is
  proven. Then try public hosts + report honestly which negotiate. VOTE: AES-GCM-only-server proof.

- **Engineer** — key length is cipher-dependent: AES-128 = 16B key / 12B iv / 16B tag; derive 16B
  (not 32B) when cipher_suite is AES-128-GCM. AAD = the 5-byte TLS record header; nonce = static_iv
  XOR seq (same as ChaCha, RFC 8446). Add aesgcm.c to build_efi OBJS + Makefile CORE_SRCS + every
  test that links tls.c. VOTE: ship + verify.

- **Pathfinder** — a second real AEAD widens which real endpoints we can reach. Honest: offering
  AES-GCM may not be enough for every host (GitHub needs more — ALPN/groups); that's the next rung.
  VOTE: land real AES-GCM now.

## Decision (5/5)
Implement real AES-128-GCM (aesgcm.c), host-test vs FIPS-197 + GCM TC2/TC3/TC4 + tamper FIRST, wire
into TLS wrap/unwrap/set_traffic_keys/ClientHello branching on cipher_suite, verify live vs an
AES-GCM-only openssl server (+ public hosts), keep ChaCha green. GitHub's remaining gap (beyond the
cipher) = future rung. Creed: v2.93.0 (no 6), guardian not daemon, 17/prime in spirit, light over
evil.
