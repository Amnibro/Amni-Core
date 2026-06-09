# Checklist — TLS in the OS + in-VM self-test v2.40.0

- [x] Back up efi_main.c, build_efi.sh, tls.h, run_tests.sh -> backups/*.v2.40.0.bak
- [x] src/networking/tls_selftest.c: shared amni_tls_selftest() (in-memory pipe + server stub
      + client handshake, no stdio, returns 5-bit mask; 0x1F = all pass)
- [x] tls.h: decl int amni_tls_selftest(void)
- [x] build_efi.sh OBJS += networking/tls, networking/tls_selftest, kernel/chacha20poly1305,
      kernel/x25519
- [x] efi_main.c: #include tls.h; `tlstest` command -> amni_tls_selftest(), print 5 checks + result
- [x] retire tests/test_tls_handshake_flow.c -> tests/test_tls_selftest.c (calls shared fn);
      update run_tests.sh (dropped flow test, added selftest test)
- [x] host-verify test_tls_selftest 0x1F (all 5 PASS)
- [x] build_all OK (tls links into BOOTX64.EFI clean, 534528 bytes); run_tests green (5399 + groups)
- [x] boot_smoke PASS (no BSS/stack regression)
- [x] qshot: ran `tlstest` live in QEMU -> screenshot build/tlstest.png: all 5 checks yes,
      result=0x1F => TLS 1.3 HANDSHAKE VERIFIED IN-OS
- [x] changelog + architecture-map; version v2.40.0
- [x] refresh USB D:
- [ ] NEXT: coop_fetch_tick https path (pump cooperative TCP via send/recv cb) -> live
      `fetch https://...` in QEMU (ChaCha20-only, cert skip honest)
