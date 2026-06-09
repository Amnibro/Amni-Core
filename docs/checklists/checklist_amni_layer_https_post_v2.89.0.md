# Checklist — Amni-Layer/Linux: HTTPS POST (method+body) from JavaScript (THE API SHAPE) v2.89.0

- [x] Guardian council (guardian_council_https_post.md) + backups (*.v2.89.0.bak)
- [x] efi_main.c: extend `https_run_to` -> `https_run_to(method,body,bodylen,out,outcap,outlen)`
      (GET when no body; POST builds Content-Type: application/json + Content-Length + appends body;
      req[640]/rec[800] sized for a small JSON body in one TLS record); `https_run()` ->
      `https_run_to("GET",0,0,0,0,0)`
- [x] efi_main.c: `amni_net_https_fetch` -> `amni_net_https_req(ip,port,host,path,method,body,bodylen,
      out,cap)` (same sync ARP+TCP+gFetch setup; passes method/body to https_run_to)
- [x] efi_syscalls.h: ctx fn-ptr `https_fetch` -> `https_req` (method+body sig); efi_main `linux` cmd
      sets gSyscallCtx.https_req
- [x] efi_syscalls.c: `amnis://HOST:PORT/path` scheme -- a `#` after the path = POST, the trailing
      raw bytes are the body (GET otherwise); host parse also stops at `#`; honest errno map intact
- [x] programs/jspost.js (std.open("amnis://10.0.2.2:8443/echo#{json}").readAsString()); build_all
      stages jspost.js. New scripts/tls_echo_server.py (Python TLS 1.3 echo: do_POST returns body).
- [x] build_all OK (BOOTX64.EFI 581120 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS (4/4)
- [x] VERIFY LIVE (THE API SHAPE): host `python scripts/tls_echo_server.py 8443` (TLS 1.3, reachable
      at 10.0.2.2:8443 via SLIRP); scripts/qpost_js.ps1: `linux qjs -m jspost.js` ->
      `POSTing {"q":17,"msg":"Rao from Amni-Core"} ... got 233 bytes back over REAL TLS: HTTP/1.0 200 OK
      / Server: BaseHTTP Python/3.12.10 / {"echo":{"q":17,"msg":"Rao from Amni-Core"},"server":"amni-tls-echo"}`,
      BODY ROUND-TRIPPED, exit 0 (build/jspost.png). Server log confirms `POST /echo` received.
- [x] changelog + architecture-map + memory; engineering build v2.89.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + jspost.js)
- [ ] NEXT: DNS-by-name for amnis://HOST/ (net_send_udp DNS + net_check_dns sync) so a real API
      hostname resolves; cert-chain verification (x509.c); a JS fetch() helper module -> POST to a
      real API endpoint = Claude on the subscription
