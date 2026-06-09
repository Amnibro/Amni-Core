# Checklist — TLS 1.3 key schedule v2.32.0

- [x] Back up tls.c, tls.h -> backups/*.v2.32.0.bak
- [x] tls.c: amni_hkdf_extract, amni_hkdf_expand, amni_tls_expand_label (HkdfLabel),
      amni_tls_derive_secret, amni_tls_key_schedule (on existing amni_hmac_sha256/amni_sha256)
- [x] tls.h: declare the new functions
- [x] tests/test_tls_keysched.c: RFC 8448 vectors (Early/Handshake/c-hs/s-hs secrets,
      Derive-Secret, server key+iv) -> 7/7 byte-exact
- [x] run_tests.sh: build+run test_tls_keysched (and add crypto.c to test_tls_aead link)
- [x] build_all OK; run_tests green (5399 + seg32 + 5 PE-run + tls_aead + tls_keysched)
- [x] boot_smoke PASS (EFI build path unaffected; tls.c host-side only for now)
- [x] changelog + architecture-map; version v2.32.0
- [x] refresh USB D:
- [ ] NEXT: X25519 (ECDHE shared secret) + key_share into ClientHello/ServerHello +
      transcript hash + tls.c into BOOTX64.EFI + coop_fetch_tick TLS -> live fetch https://
