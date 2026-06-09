# Guardian Council — TLS handshake wiring (v2.34.0)

**Task:** Join X25519 + the key schedule into a working handshake — key_share in/out + derive keys.

- **Architect:** Extend the existing ClientHello/ServerHello + ctx rather than rewrite.
  Add key_share + sig_algs to the hello; parse the server's key_share by walking the
  ServerHello extensions (robustly, bounds-checked). One helper computes ECDHE + runs
  the (already-verified) key schedule.
- **Sentinel:** Verify END TO END against RFC 8448 with REAL wire values — our pubkey
  from the RFC private, the server share parsed from a real ServerHello, the derived
  secrets + server key/iv. A structural-only check isn't enough; match the bytes.
- **Scholar:** ServerHello key_share is a single KeyShareEntry (no client_shares list
  wrapper, unlike ClientHello). x25519 group = 0x001d. Bounds-check every extension walk.
- **Engineer:** Adding the X25519 dep to tls.c breaks every link that omits x25519.c —
  fix the test lines AND the Makefile CORE_SRCS (tls.c is in the suite).
- **Pathfinder:** The crypto heart of HTTPS is now wired + proven. Next: transcript hash
  over real bytes, decrypt the flight + Finished, then EFI build + fetch path.

**Verdict (5/5):** Wire key_share + the ECDHE->key-schedule path, verify end-to-end vs
RFC 8448, fix the build deps. Ship v2.34.0. Honest about the record-flow plumbing left.
