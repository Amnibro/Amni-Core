# Checklist — Amni-Layer/Linux: LIVE public-host chain trust to a real root CA v2.99.0

- [x] Guardian council (guardian_council_public_root_trust.md) + backups (*.v2.99.0.bak)
- [x] Identified a stable all-RSA-SHA256 target: valid-isrgrootx1.letsencrypt.org sends leaf <- YR2 <-
      Root YR (3 certs, all sha256WithRSAEncryption), chaining to ISRG Root X1 (RSA-4096)
- [x] Extracted REAL ISRG Root X1 from the system CA bundle (mingw64 ca-bundle.crt, 150 certs) -> DER
      (build/roots/isrg_x1.der, 1391 bytes)
- [x] include/amni_core/trust_roots.h: now a trust_roots ARRAY = {test RSA CA, test EC CA, ISRG Root
      X1} + AMNI_TRUST_ROOT_COUNT; efi_main https_run_to iterates all embedded roots
- [x] build_all OK (BOOTX64.EFI 625152 bytes); run_tests green (5399 + all crypto/chain tests);
      boot_smoke PASS (4/4)
- [x] VERIFY LIVE (TRUSTED HTTPS TO THE REAL INTERNET): scripts/qisrg_js.ps1 -> `linux qjs -m
      jsisrg.js` -> fetch https://valid-isrgrootx1.letsencrypt.org/ ->
      `[dns] valid-isrgrootx1.letsencrypt.org -> 54.176.74.23` +
      `[tls] cert CN=valid-isrgrootx1.letsencrypt.org issuer=YR2 chain=3 host=OK dates=valid ->
      TRUSTED (chain verified to embedded root)` + status 200, 4067 bytes, server=nginx
      (build/jsisrg.png). A real public host, full 3-cert chain walked (incl an RSA-4096 verify of Root
      YR by ISRG Root X1), cryptographically TRUSTED by Amni-Core's own crypto.
- [x] changelog + architecture-map + memory; engineering build v2.99.0 (OS v0.17.0)
- [x] refresh USB D: (build_all THEN copy); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v3.00.0): embed more public roots (DigiCert/Baltimore for Cloudflare, Google GTS) so
      example.com/jsonplaceholder/GitHub verify TRUSTED too; then fail-closed on chain for named hosts
      with an embedded root; then a real authenticated API call from JS = the telemetry endpoint
