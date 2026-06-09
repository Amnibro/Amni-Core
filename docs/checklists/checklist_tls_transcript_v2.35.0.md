# Checklist — TLS transcript + Finished v2.35.0

- [x] Back up tls.c, tls.h -> backups/*.v2.35.0.bak
- [x] tls.h: include crypto.h, ctx += amni_sha256_ctx_t transcript; new fn decls
- [x] tls.c: transcript_init/update/hash (running SHA256, non-destructive via ctx copy),
      finished_key (Expand-Label "finished"), finished_verify_data (HMAC(fk, transcript_hash))
- [x] tests/test_tls_transcript.c: RFC 8448 CH+SH bytes -> hello hash 860c06ed... (5/5);
      non-destructive; incremental==one-shot; verify_data deterministic
- [x] host-verify 5/5 byte-exact
- [x] run_tests.sh: build+run test_tls_transcript
- [x] build_all OK; run_tests green (5399 + seg32 + 5 PE-run + 5 crypto/tls tests)
- [x] boot_smoke PASS
- [x] changelog + architecture-map; version v2.35.0
- [x] refresh USB D:
- [ ] NEXT: decrypt ServerHello..Finished flight + verify server Finished + send client Finished +
      app traffic secrets; then add tls.c+x25519.c to BOOTX64.EFI + coop_fetch_tick https -> live fetch
