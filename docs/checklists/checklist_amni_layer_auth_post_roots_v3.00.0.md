# Checklist — Amni-Layer/Linux: authenticated HTTPS POST (telemetry shape) + more roots v3.00.0

- [x] Guardian council (guardian_council_auth_post_roots.md) + backups (*.v3.00.0.bak)
- [x] Custom-header support: efi_syscalls.h https_req += xhdr; efi_main https_run_to += xhdr (emits
      extra header lines before the trailing headers); amni_net_https_req threads it; the `amnis://`
      scheme parses `#<headers>\r\n\r\n<body>` (back-compat: `#body` with no \r\n\r\n = body only);
      fetch.js opts.headers -> "Name: value" lines
- [x] Embedded more real public roots: extracted GlobalSign Root CA (889B) + DigiCert Global Root CA
      (947B) from the system CA bundle -> DER -> trust_roots[] array (now {test RSA, test EC, ISRG X1,
      GlobalSign, DigiCert})
- [x] build_all OK (BOOTX64.EFI 627712 bytes); run_tests green (5399 + all crypto/chain tests);
      boot_smoke PASS (4/4)
- [x] VERIFY LIVE -- THE TELEMETRY SHAPE: scripts/qtel_js.ps1 -> `linux qjs -m jstel.js` -> authenticated
      POST to https://postman-echo.com/post (Authorization: Bearer + X-Amni-Client headers + JSON body
      {event,prime:17,ok}) -> status 200, server echoed `Authorization=YES body=YES` ->
      "REAL authenticated JSON POST round-trip over TRUSTED TLS -- the exact API-client shape, ALL OK"
      (build/jstel.png). The custom-header plumbing works end-to-end.
- [x] VERIFY LIVE -- jsapi.js (example.com/jsonplaceholder/github) all fetch 200 (host+date accept).
      HONEST chain-trust result: ALL print "chain UNVERIFIED (root not in store)" because their chains
      use ECDSA-P384 intermediates (LE E8, Google WE1/GTS Root R4) which our P-256-only ECDSA verify
      can't handle, and example.com chains to un-embedded SSL.com roots. Only the all-RSA LE host
      (valid-isrgrootx1, v2.99) verifies TRUSTED.
- [x] docs/p384_plan.md: ECDSA-P384 + SHA-384 is the scoped next rung for broad modern-chain trust
- [x] changelog + architecture-map + memory; engineering build v3.00.0 (OS v0.17.0)
- [x] refresh USB D: (build_all THEN copy); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v3.01.0): ECDSA-P384 + SHA-384 verify (host-tested vs a real P-384 cert link) + embed GTS
      Root R4 / LE E-roots -> jsonplaceholder/postman-echo/more verify TRUSTED -> fail-closed on chain
      for named hosts that chain to an embedded root -> the real authenticated API call to a trusted endpoint
