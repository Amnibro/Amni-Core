# Checklist — Amni-Layer/Linux: DNS-by-name + a JS fetch() API (the full by-name stack) v2.90.0

- [x] Guardian council (guardian_council_dns_fetch_api.md) + backups (*.v2.90.0.bak)
- [x] efi_main.c: `amni_net_dns_resolve(host,out_ip[4])` -- SYNCHRONOUS resolver mirroring
      amni_net_tcp_fetch (ARP gateway -> dns_build_query -> net_send_udp(gDnsServer,53) -> poll
      net_check_dns w/ stall_ms, 5 retransmits x 120x10ms); prints `[dns] host -> a.b.c.d` to serial
      for honest diagnostics; returns 0/-1/-2/-3/-4
- [x] efi_syscalls.h: ctx += dns_resolve fn ptr; efi_main `linux` cmd sets gSyscallCtx.dns_resolve
- [x] efi_syscalls.c: amni:// + amnis:// schemes detect a NON-numeric host (isname) -> dns_resolve
      -> ip; keep the host string as the real Host header (was hardcoded "amni") / TLS SNI. Plain
      amni:// also gained `#body`->POST (req[640]) so fetch() is uniform across http/https.
- [x] programs/fetch.js (fetch(url,opts): http->amni / https->amnis, #body for non-GET, parses
      ->{status,headers,body,json()}) + programs/jsname.js (GET example.com by name) +
      programs/jsfetchapi.js (fetch() GET-by-name + HTTPS POST). build_all stages all three.
- [x] build_all OK (BOOTX64.EFI 583168 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS (4/4)
- [x] VERIFY LIVE (REAL INTERNET, BY NAME): scripts/qname_js.ps1 (net VM + Python TLS echo + `dns
      server 10.0.2.3`):
      - `linux qjs -m jsname.js` -> `[dns] example.com -> 104.20.23.154 / fetched 797 bytes HTTP/1.1
        200 OK Server: cloudflare / GOT 'Example Domain' over real internet`, exit 0 (build/jsname.png)
      - `linux qjs -m jsfetchapi.js` -> fetch() GET example.com by name (status 200, Example Domain)
        + fetch() POST {q:17,who:'Rikku'} -> `{"echo":{"q":17,"who":"Rikku"},"server":"amni-tls-echo"}`
        BODY ROUND-TRIPPED, `a real fetch() API over the Amni-Core net stack -- ALL OK`, exit 0
        (build/jsfetchapi.png). DNS resolved different Cloudflare IPs per call = genuine live DNS.
- [x] changelog + architecture-map + memory; engineering build v2.90.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + fetch.js + jsname.js + jsfetchapi.js)
- [x] REPO: git init + commit + push to PRIVATE GitHub 'Amni-Core' (the maintainer's call)
- [ ] NEXT: cert-chain verification (x509.c, validate server cert, fail-closed) so HTTPS-by-name to a
      real API is trustworthy -> then a real API call from JS = Claude on the subscription
