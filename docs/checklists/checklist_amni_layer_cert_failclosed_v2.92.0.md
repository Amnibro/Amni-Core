# Checklist — Amni-Layer/Linux: trusted clock + FAIL-CLOSED cert validation v2.92.0

- [x] Guardian council (guardian_council_cert_failclosed.md) + backups (*.v2.92.0.bak)
- [x] x509.c/x509.h: public `amni_x509_epoch_ms(y,mo,da,hh,mi,se)` (extracted from parse_utc, reused
      by it); host-tested in test_x509 (1970/2000/2026/leap-year/ordering)
- [x] efi_main.c: https_run_to reads real time via gRT->get_time (year>=2020 = sane) -> now_ms;
      checks cert.not_before_ms <= now <= cert.not_after_ms (dates) + host-match (NAMED hosts only;
      IP literals = ip-skip); prints `[tls] cert CN=.. issuer=.. SANs=N host=OK/MISMATCH/ip-skip
      dates=valid/EXPIRED/unchecked -> accepted/REJECTED`. FAIL-CLOSED: reject -> return -1 (JS
      open() fails). Does NOT break local IP-literal echo tests (host=ip-skip).
- [x] build_all OK (BOOTX64.EFI 590848 bytes); run_tests green (5399 + test_x509 PASS incl epoch);
      boot_smoke PASS (4/4)
- [x] VERIFY LIVE -- POSITIVE (valid certs accepted): scripts/qcert_js.ps1 -> `date` shows
      2026-06-09 (clock sane); `linux qjs -m jsapi.js` -> example.com `[tls] cert CN=example.com
      issuer=Cloudflare TLS Issuing ECC CA 3 host=OK dates=valid -> accepted` 200; jsonplaceholder
      `CN=typicode.com issuer=WE1 host=OK dates=valid -> accepted` 200 + JSON parsed
- [x] VERIFY LIVE -- NEGATIVE (expired cert rejected): scripts/qexpired_js.ps1 (Python TLS echo with
      an openssl-minted expired cert notAfter 2020) -> `linux qjs -m jshttps.js` ->
      `[tls] cert CN=localhost issuer=localhost SANs=0 host=ip-skip dates=EXPIRED/NYV -> REJECTED
      (fail-closed)` -> jshttps open failed. The 2026 clock rejected the 2020 cert.
- [x] AES-128-GCM SCOPED (not faked): docs/aes_gcm_plan.md -- in-tree "AES-256-CTR" is a SHA-256
      SIMULATION, so real AES-128 (FIPS-197) + GHASH + GCM is needed; plan = NIST-vector host test
      first, then TLS record-layer wiring branching on cipher_suite. NEXT rung.
- [x] changelog + architecture-map + memory; engineering build v2.92.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v2.93.0): real AES-128-GCM (NIST-vector host-tested) + add 0x1301 to ClientHello + TLS
      AEAD selection by cipher_suite -> negotiate with GitHub-class hosts; then chain-to-CA-root sig
      verification (embed roots + ECDSA/RSA verify) -> a trusted authenticated API call from JS
