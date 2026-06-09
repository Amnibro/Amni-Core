# Checklist — TLS 1.3 client handshake driver v2.39.0

- [x] Back up tls.c, tls.h -> backups/*.v2.39.0.bak
- [x] tls.h: amni_tls_io_send/recv fn-ptr typedefs + decl amni_tls_client_handshake
- [x] tls.c: tls_read_rec (5-byte hdr + body), tls_pull_hs (read 1 record, skip CCS, unwrap,
      append to reassembly), amni_tls_client_handshake state machine: CH+transcript ->
      ServerHello parse+transcript -> handshake_secrets -> install hs keys -> read+reassemble
      encrypted flight (transcript EE/Cert/CertVerify opaque) -> verify server Finished (hash
      BEFORE fold) -> app secrets -> send client Finished (c_hs key) -> switch to app keys.
      Static reassembly/record buffers.
- [x] tests/test_tls_handshake_flow.c: in-memory pipe, test plays server (ChaCha20-Poly1305):
      SH+key_share, CCS, encrypted EE/Cert/CertVerify + Finished flight (multi-record).
      Assert: handshake returns 1; client c_ap/s_ap == server's; server verifies client
      Finished; post-handshake app record round-trips both directions. 5/5 PASS
- [x] host-verify (5/5 on first real run)
- [x] run_tests.sh: build+run test_tls_handshake_flow
- [x] build_all OK (BOOTX64.EFI 504832 bytes); run_tests green (5399 + seg32 + 5 PE-run +
      8 crypto/tls tests)
- [x] boot_smoke PASS
- [x] changelog + architecture-map; version v2.39.0
- [x] refresh USB D:
- [ ] NEXT: add tls.c/x25519.c to build_efi.sh OBJS + coop_fetch_tick https path ->
      live `fetch https://...` in QEMU (ChaCha20-only, cert skip honest)
