# Guardian Council — X25519 key exchange (v2.33.0)

**Task:** Implement X25519 (Curve25519) — the ECDHE primitive the TLS key schedule consumes.

- **Architect:** Self-contained module (x25519.c/.h); no deps. Follow the public-domain
  TweetNaCl crypto_scalarmult — compact, audited, correct — rather than risk a novel
  field-arithmetic bug.
- **Sentinel:** Constant-time conditional swaps (no secret-dependent branches). Verify
  byte-exact against RFC 7748, AND verify the actual DH property: two parties derive the
  SAME shared secret. NEVER hand-wave crypto.
- **Scholar:** RFC 7748: clamp the scalar (clear low 3 bits of byte0, set bit 254, clear
  bit 255), Montgomery ladder over 255 bits, field mod 2^255-19. §6.1 gives the canonical
  Alice/Bob DH vectors.
- **Engineer:** Host test = the verification for crypto. 6 vectors: 2 scalarmult + 2 base
  pubkeys + the shared secret on both sides (must match).
- **Pathfinder:** With X25519 + the key schedule both RFC-verified, the crypto core of
  HTTPS is complete. Next: wire key_share into the hello messages + transcript hash + run
  the schedule on the real shared secret; then into the EFI build + fetch path.

**Verdict (5/5):** Add x25519.c + RFC 7748 test. Ship v2.33.0. Honest about the
handshake wiring that remains for a live fetch.
