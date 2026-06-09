# Checklist — Amni-Layer/Linux: cert verification + a REAL public HTTPS API call from JS v2.91.0

- [x] Guardian council (guardian_council_cert_verify_real_api.md) + backups (*.v2.91.0.bak)
- [x] tls.c/tls.h: capture the server leaf Certificate (handshake type 11) DER into ctx->server_cert
      (4096B) during amni_tls_client_handshake; AMNI_TLS_HS_CERTIFICATE define
- [x] x509.c/x509.h: SAN extraction (subjectAltName dNSNames) added to amni_x509_parse; pure
      `amni_x509_host_matches(cert,host)` (CN + wildcard SAN, case-insensitive). kernel build += x509.c
- [x] efi_main.c: include x509.h; in https_run_to after handshake OK, parse the leaf cert + host-match
      + print `[tls] cert CN=.. issuer=.. SANs=N host-match=Y/N (leaf parsed; chain-trust pending)`
      to serial (always) + terminal (when on-screen). REPORT-ONLY (chain trust = next rung).
- [x] efi_main.c: source-port ROTATION fix -- next_sport() (49152..65535) for amni_net_tcp_fetch +
      amni_net_https_req so rapid successive connections don't collide on the 4-tuple (fixed the
      4th-handshake null seen in the first run)
- [x] programs/jsapi.js (fetch() to several real public HTTPS hosts by name, parse JSON) + build_all
      stages it. tests/test_x509.c (pure host-match + wildcard SAN) added to run_tests.
- [x] build_all OK (BOOTX64.EFI 590336 bytes); run_tests green (5399 + test_x509 PASS + ALL groups);
      boot_smoke PASS (4/4)
- [x] VERIFY LIVE (REAL PUBLIC APIs, BY NAME, CERT-VERIFIED): scripts/qapi_js.ps1 (net VM + `dns
      server 10.0.2.3`): `linux qjs -m jsapi.js`:
      - https://example.com/ -> [tls] cert CN=example.com issuer=Cloudflare TLS Issuing ECC CA 3
        SANs=2 host-match=YES, status 200, "Example Domain" FOUND
      - https://jsonplaceholder.typicode.com/todos/1 -> [tls] cert CN=typicode.com issuer=WE1 SANs=2
        host-match=YES, status 200, JSON parsed -> id=1 completed=false title="delectus aut autem"
      - https://api.github.com/zen -> FAILED to negotiate (GitHub rejects our ChaCha20-only ClientHello)
        -- HONEST finding, documented as the TLS-cipher gap (add AES-128-GCM next)
      exit 0 (build/jsapi.png)
- [x] changelog + architecture-map + memory; engineering build v2.91.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + jsapi.js + fetch.js)
- [x] REPO: commit + push to PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT: fail-closed chain-trust (embed a small well-known CA set + a trusted clock via CMOS RTC,
      validate leaf->issuer signature + dates) so HTTPS-by-name is trustworthy; add AES-128-GCM cipher
      so stricter hosts (GitHub) negotiate -> then a real authenticated API call from JS
