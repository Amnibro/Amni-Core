# Guardian Council — TLS 1.3 key schedule (v2.32.0)

**Task:** Land the HKDF-Expand-Label key schedule — the missing keystone of HTTPS.

- **Architect:** Build on what exists (amni_hmac_sha256, amni_sha256, ChaCha20-Poly1305,
  the record layer). Add only HKDF-Extract/Expand + the TLS-specific Expand-Label/
  Derive-Secret + the secret chain. Keep it in tls.c.
- **Sentinel:** Crypto must be byte-exact, never "looks right." Verify against RFC 8448
  (the canonical TLS 1.3 trace) — exact intermediate values for every secret + the
  server key/iv. A mismatch is a bug, full stop.
- **Scholar:** TLS 1.3 §7.1: Early Secret = HKDF-Extract(0,PSK); Derive-Secret uses the
  empty-string transcript hash for "derived"; Expand-Label prefixes "tls13 ". Get the
  HkdfLabel struct byte-for-byte (u16 len, u8-len label, u8-len context).
- **Engineer:** Host unit test IS the verification for crypto (no QEMU visual). 7
  RFC-8448 vectors. Keep the existing test_tls_aead green (add crypto.c to its link).
- **Pathfinder:** This removes the hs_key placeholder. Remaining for live HTTPS:
  X25519 (the ECDHE secret), key_share wiring, transcript hash, tls.c into the EFI
  build. Browser-relevant regardless of the Wine-vs-custom strategy.

**Verdict (5/5):** Implement the HKDF key schedule + RFC 8448 test. Ship v2.32.0.
Honest about the X25519/handshake-wiring that remains for a live fetch.
