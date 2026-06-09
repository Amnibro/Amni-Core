# Checklist — live in-VM https fetch v2.42.0

- [x] Back up efi_main.c -> backups/efi_main.c.v2.42.0.bak
- [x] efi_main.c: gFetchHttps flag; fetch parser detects https:// (strip, default port 443,
      set flag)
- [x] efi_main.c: TCP-stream shim above coop_fetch_tick -- gHttps* globals, https_seed
      (rdtsc->sha256, weak/honest), https_send (segment + net_send_tcp PSH|ACK + advance seq),
      https_pump_once (net_check_tcp -> buffer in-order data + ACK, handle FIN), https_recv
      (drain buffer, pump w/ stall_ms watchdog ~5s), https_run (init+seed -> handshake ->
      wrap GET -> read+unwrap response, skip ct=22 -> print body)
- [x] efi_main.c: coop_fetch_tick phase 3 -> if gFetchHttps after ESTABLISHED, run https_run
      and finish; else existing plaintext GET
- [x] scripts/qfetch_https.ps1: start local openssl s_server ChaCha20 -HTTP; QEMU usernet;
      drive dhcp + `fetch https://10.0.2.2:PORT/hi.txt`; capture serial + screenshot
- [x] build_all OK (BOOTX64.EFI 537088 bytes); run_tests green (5399 + 8 crypto/tls groups);
      boot_smoke PASS
- [x] VERIFIED LIVE in QEMU: real TLS 1.3 ChaCha20 handshake + decrypted served body
      "AMNI-HTTPS-OK..." on screen (build/https.png) -- and a 3.8KB -www page too
- [x] changelog + architecture-map; version v2.42.0
- [x] refresh USB D:
- [ ] NEXT: cert validation (x509 parse + chain + SNI name match -- x509.c exists);
      fetch->DIB blit; amni-browse plumbing
