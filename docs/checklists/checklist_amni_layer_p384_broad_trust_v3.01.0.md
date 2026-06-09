# Checklist — Amni-Layer/Linux: ECDSA-P384 + SHA-384 -> broad trusted HTTPS + trusted auth POST v3.01.0

- [x] Guardian council (guardian_council_p384_broad_trust.md) + backups (*.v3.01.0.bak)
- [x] NEW src/kernel/sha512.c + sha512.h: SHA-384 (SHA-512 core, 80 rounds, SHA-384 IV, 48-byte out).
      HOST-TEST tests/test_sha384.c vs FIPS "abc" + empty KATs -- ALL PASS.
- [x] NEW src/kernel/ec_p384.c + ec_p384.h: NIST P-384 (12-limb field, Jacobian a=-3, scalar mul) +
      amni_ecdsa_p384_verify. HOST-TEST tests/test_ecdsa384.c vs a REAL openssl secp384r1/SHA-384 sig
      + tamper/wrong-key -- ALL PASS bit-exact.
- [x] x509.c: amni_x509_ec_pubkey reports coordlen (32=P-256 / 48=P-384, from the point length);
      amni_x509_ecdsa_sig pads r,s to coordlen; amni_x509_sigalg += ECDSA-SHA384 (OID 1.2.840.10045.4.3.3
      -> 3). certverify.c amni_cert_signed_by dispatches RSA-SHA256 / ECDSA-P256-SHA256 / ECDSA-P384-SHA384
      by (sigalg, issuer curve).
- [x] Embedded modern ECDSA-P384 roots: ISRG Root X2 (543B) + GTS Root R4 (525B) from the CA bundle ->
      trust_roots[] (now 7 roots: test RSA, test EC, ISRG X1, GlobalSign, DigiCert, ISRG X2, GTS R4)
- [x] kernel build: kernel/ec_p384 + kernel/sha512 in build_efi.sh OBJS + Makefile CORE_SRCS;
      test_sha384 + test_ecdsa384 in run_tests; test_chain/eccertlink link lines updated
- [x] build_all OK (BOOTX64.EFI 639488 bytes); run_tests green (5399 + test_sha384 + test_ecdsa384 +
      test_chain + all crypto/chain tests); boot_smoke PASS (4/4)
- [x] VERIFY LIVE -- BROAD TRUST + TRUSTED AUTH POST (scripts/qtel_js.ps1): `linux qjs -m jsapi.js` ->
      jsonplaceholder.typicode.com (WE1, chain=3) -> TRUSTED (chain verified to embedded root) [now
      that P-384 links verify]; `linux qjs -m jstel.js` -> postman-echo.com (E8, chain=2) -> TRUSTED +
      authenticated Bearer+JSON POST round-trip (Authorization=YES body=YES, 200) = the COMPLETE
      telemetry shape over a chain-verified connection (build/jstel.png). github (Sectigo)/example.com
      (SSL.com) stay UNVERIFIED -- their roots not embedded (data, not algorithm).
- [x] changelog + architecture-map + memory + p384_plan status; engineering build v3.01.0 (OS v0.17.0)
- [x] refresh USB D: (build_all THEN copy); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v3.02.0): fail-closed on chain for named hosts that chain to an embedded root (keep
      accept-with-warning for un-embedded roots); embed Sectigo/SSL.com roots for github/example.com;
      then the real authenticated API call to a trusted endpoint = the telemetry path
