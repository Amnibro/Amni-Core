# Checklist — TLS handshake wiring v2.34.0

- [x] Back up tls.c, tls.h -> backups/*.v2.34.0.bak
- [x] tls.h ctx += x25519_priv/pub, server_pub, have_server_share, c/s_hs_traffic; new fn decls
- [x] build_client_hello: add signature_algorithms (0x000d) + key_share (0x0033, x25519, our pub)
- [x] parse_server_hello: walk extensions, extract server key_share (0x0033/0x001d) -> server_pub
- [x] amni_tls_set_x25519_priv (priv -> pub), amni_tls_handshake_secrets (X25519->key_schedule),
      amni_tls_traffic_key_iv (Expand-Label key/iv); tls.c #include x25519.h
- [x] tests/test_tls_handshake.c: RFC 8448 end-to-end (pub, CH key_share, parse SH share, secrets, key/iv)
- [x] host-verify 7/7 byte-exact
- [x] run_tests.sh: build+run test_tls_handshake; add x25519.c to tls_aead/tls_keysched links
- [x] Makefile CORE_SRCS += x25519.c (suite links tls.c which now needs it)
- [x] build_all OK; run_tests green (5399 + seg32 + 5 PE-run + 4 crypto/tls tests)
- [x] boot_smoke PASS
- [x] changelog + architecture-map; version v2.34.0
- [x] refresh USB D:
- [ ] NEXT: running transcript hash over real bytes; decrypt SH..Finished flight + verify/send Finished
      + app keys; add tls.c+x25519.c to BOOTX64.EFI + coop_fetch_tick -> live fetch https://
