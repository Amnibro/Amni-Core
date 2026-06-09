# Checklist — TLS master + application traffic secrets v2.37.0

- [x] Back up tls.c, tls.h -> backups/*.v2.37.0.bak
- [x] tls.h: ctx += hs_secret/master_secret/c_ap_traffic/s_ap_traffic; decls for
      amni_tls_master_secret, amni_tls_app_traffic_secrets, amni_tls_application_secrets
- [x] tls.c: amni_tls_handshake_secrets now stores ctx->hs_secret; master_secret
      (derived "derived"+HKDF-Extract 0-IKM); app_traffic_secrets (Expand-Label
      "c ap traffic"/"s ap traffic", transcript_hash); application_secrets ctx wrapper
- [x] tests/test_tls_appsecrets.c: RFC 8448 full chain — key_schedule(ecdhe,hello)->
      handshake_secret (assert), master (assert), c/s ap traffic (assert: self-validates
      transcript hash), server+client app key/iv (assert). 9/9 PASS
- [x] host-verify byte-exact vs RFC 8448 (also CORRECTED stale notes: server ap iv =
      cf782b88dd83549aadf1e984; transcript hash tail = ...000eaada...)
- [x] run_tests.sh: build+run test_tls_appsecrets
- [x] build_all OK (BOOTX64.EFI 504832 bytes); run_tests green (5399 + seg32 + 5 PE-run +
      6 crypto/tls tests)
- [x] boot_smoke PASS
- [x] changelog + architecture-map; version v2.37.0 (skipped 2.36 — has a 6)
- [x] refresh USB D: (BOOTX64.EFI + 15 programs)
- [ ] NEXT: sequence live flight (decrypt ServerHello..Finished, verify server Finished,
      switch to app keys) + add tls.c/x25519.c to BOOTX64.EFI + coop_fetch_tick https path
