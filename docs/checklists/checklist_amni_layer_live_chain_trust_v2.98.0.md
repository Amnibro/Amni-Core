# Checklist — Amni-Layer/Linux: LIVE chain-to-trusted-root verification v2.98.0

- [x] Guardian council (guardian_council_live_chain_trust.md) + backups (*.v2.98.0.bak)
- [x] x509.c: amni_x509_sigalg (RSA-SHA256 = 1, ECDSA-SHA256 = 2, by OID) + declared
- [x] NEW src/kernel/certverify.c + include/amni_core/certverify.h: amni_cert_signed_by (verify child's
      sig with issuer pubkey, RSA or ECDSA by sigalg) + amni_cert_verify_chain (walk leaf..top, verify
      each link, require top signed by an embedded trusted root, enforce leaf hostname + all dates)
- [x] HOST-TEST tests/test_chain.c -- 6 cases ALL PASS: RSA chain->embedded root =1, ECDSA chain->root
      =1, RSA-leaf/wrong-EC-root =0, EC-leaf/wrong-RSA-root =0, wrong-hostname =0, expired (future now) =0
- [x] tls.c: capture the FULL Certificate chain (up to 4 certs) into ctx->server_chain + chain_off/len/
      count (kept ctx->server_cert = leaf for back-compat)
- [x] include/amni_core/trust_roots.h: embedded TEST root CA DER (build/rsakat/ca.der RSA + build/eckat/
      eca.der ECDSA) via xxd -i
- [x] efi_main.c https_run_to: build chain from ctx, amni_cert_verify_chain(chain, count, host(NULL for
      IP), now, embedded-roots, 2); print "[tls] cert CN=.. chain=N host=.. dates=.. -> TRUSTED (chain
      verified to embedded root) / accepted (chain UNVERIFIED) / REJECTED". KEEP accepting on host+date.
- [x] kernel build: kernel/certverify in build_efi.sh OBJS + Makefile CORE_SRCS; test_chain in run_tests
- [x] build_all OK (BOOTX64.EFI 623616 bytes); run_tests green (5399 + test_chain + ecdsa/eccertlink/rsa/
      certlink/aesgcm/x509 + ALL groups); boot_smoke PASS (4/4)
- [x] VERIFY LIVE (THE CAPSTONE): scripts/qtrust_js.ps1 -- openssl s_server presents the rsakat LEAF
      (whose CA is the embedded RSA root); `linux qjs -m jshttps.js` -> "[tls] cert CN=leaf.amni.test
      issuer=Amni Test Root chain=1 host=ip-skip dates=valid -> TRUSTED (chain verified to embedded
      root)" + fetched 3869 bytes over real TLS. A cryptographically TRUSTED TLS connection in-VM,
      verified to a root entirely by Amni-Core's own crypto (build/jstrust.png).
- [x] changelog + architecture-map + memory; engineering build v2.98.0 (OS v0.17.0)
- [x] refresh USB D: (build_all THEN copy); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v2.99.0): embed REAL public root CAs (ISRG Root X1 + common ECC roots) so a LIVE public host
      (example.com / Let's Encrypt) verifies to a real trusted root -> then fail-closed on chain for
      named hosts -> a fully trusted real authenticated API call from JS = the telemetry endpoint
