# Checklist — Amni-Layer/Linux: HTTPS over TLS from a program / JavaScript (TELEMETRY RUNG) v2.88.0

- [x] Guardian council (guardian_council_https_fetch_scheme.md) + backups (*.v2.88.0.bak)
- [x] efi_main.c: refactor `https_run()` -> `https_run_to(out,outcap,outlen)` (out==0 keeps the
      terminal `fetch https://` behavior verbatim; out!=0 copies decrypted appdata to a buffer);
      `https_run()` is now a one-line wrapper
- [x] efi_main.c: `amni_net_https_fetch(ip,port,host,path,out,cap)` -- sync ARP gateway -> TCP
      SYN/SYN-ACK/ACK (src seq base 0x71C0) sets gFetchIp/gFetchMac/gFetchSp/gFetchDport +
      gHttpsSeq/gHttpsAck + resets gHttpsRxHead/Tail -> `https_run_to` -> returns plaintext HTTP
      bytes (or -1 no-net / -2 ARP / -3 no-SYN-ACK / -5 TLS-handshake-fail)
- [x] efi_syscalls.h: ctx += https_fetch fn ptr; efi_main `linux` cmd sets gSyscallCtx.https_fetch
- [x] efi_syscalls.c: efi_sys_open detects `amnis://HOST:PORT/path` (HOST=SNI string + dotted IP,
      port default 443) -> https_fetch -> stores response as a read-whole-"file" (FK_FILE, mmaped);
      honest errno map (-2->-113, -3->-111, -5->-71 ECOMM, else -101)
- [x] programs/jshttps.js (std.open("amnis://10.0.2.2:8443/").readAsString()); build_all copies
      programs/*.js -> build/ then stages jshttps.js
- [x] build_all OK (BOOTX64.EFI 579584 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS (autorun 4/4)
- [x] VERIFY LIVE (TELEMETRY MILESTONE): host `openssl s_server -tls1_3 -ciphersuites
      TLS_CHACHA20_POLY1305_SHA256 -www` on 127.0.0.1:8443 (reachable at 10.0.2.2:8443 via SLIRP);
      scripts/qhttps_js.ps1: `linux qjs -m jshttps.js` -> TLS 1.3 handshake COMPLETED -> JavaScript
      fetched 3895 DECRYPTED bytes "HTTP/1.0 200 ok ... <HTML>...", server echoed its own
      ChaCha20-Poly1305 config through the encrypted channel, exit 0 (build/jshttps.png)
- [x] changelog + architecture-map + memory; engineering build v2.88.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 579584 + jshttps.js 611)
- [ ] NEXT: DNS-by-name for amnis://HOST/ (use net_send_udp DNS + net_check_dns sync); POST
      (method+body); a JS fetch() helper module -> POST to a real API = Claude on the subscription
