# Checklist — X25519 key exchange v2.33.0

- [x] src/kernel/x25519.c + include/amni_core/x25519.h: amni_x25519 / amni_x25519_base
      (Curve25519 scalar mult, field arith mod 2^255-19, Montgomery ladder, clamp; TweetNaCl-style)
- [x] tests/test_x25519.c: RFC 7748 §5.2 vectors (2) + §6.1 DH agreement (Alice/Bob pub + shared K both sides)
- [x] host-verify: 6/6 byte-exact (shared secret 4a5d9d5b... matches on both sides)
- [x] run_tests.sh: build+run test_x25519
- [x] build_all OK; run_tests green (5399 + seg32 + 5 PE-run + tls_aead + tls_keysched + x25519)
- [x] boot_smoke PASS (EFI unchanged; x25519/tls host-side until handshake wiring)
- [x] changelog + architecture-map; version v2.33.0
- [x] refresh USB D:
- [ ] NEXT: wire X25519 key_share -> ClientHello/ServerHello + transcript hash + run key_schedule on
      real shared secret; then tls.c+x25519.c into BOOTX64.EFI + coop_fetch_tick -> live fetch https://
