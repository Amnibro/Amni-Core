# Checklist — Amni-Layer/Linux: ECDSA-P256 verify + real ECDSA cert chain-link v2.97.0

- [x] Guardian council (guardian_council_ecdsa_p256.md) + backups (*.v2.97.0.bak)
- [x] NEW src/kernel/ec_p256.c + include/amni_core/ec_p256.h: NIST P-256 -- generic 256-bit modular
      arithmetic (add/sub/mulmod-with-bit-by-bit-reduce/invmod-via-Fermat over modulus p or n),
      Jacobian point double (dbl-2001-b, a=-3) + add (add-2007-bl, equal-x/infinity edges) + scalar
      mul (double-and-add) + amni_ecdsa_p256_verify (w=s^-1; u1=z*w; u2=r*w; R=u1*G+u2*Q; Rx mod n==r)
- [x] HOST-TEST tests/test_ecdsa.c -- bit-exact vs a REAL openssl ECDSA-P256-SHA256 signature
      (verify=1) + tampered-hash rejected + tampered-s rejected + wrong-pubkey rejected. ALL PASS.
- [x] x509.c: amni_x509_ec_pubkey (04||X||Y from SPKI BIT STRING) + amni_x509_ecdsa_sig (r,s from the
      signatureValue SEQUENCE, left-padded to 32B); declared in x509.h
- [x] HOST-TEST tests/test_eccertlink.c -- REAL ECDSA CA->leaf chain link: parse leaf TBS + ECDSA sig
      + CA EC pubkey, SHA-256 the TBS, amni_ecdsa_p256_verify -> 1; tamper TBS -> 0. ALL PASS.
- [x] kernel build: kernel/ec_p256 in build_efi.sh OBJS + Makefile CORE_SRCS; test_ecdsa +
      test_eccertlink in run_tests
- [x] build_efi OK (BOOTX64.EFI 620544 bytes); run_tests green (5399 + test_ecdsa + test_eccertlink +
      test_rsa + test_certlink + test_aesgcm + test_x509 + ALL groups); boot_smoke PASS (4/4)
- [x] docs/cert_chain_plan.md updated: BOTH RSA + ECDSA-P256 chain-link verify DONE; remaining = full
      chain capture in tls.c + embedded root store + chain walk + https_run_to wiring -> LIVE trust
- [x] changelog + architecture-map + memory; engineering build v2.97.0 (OS v0.17.0)
- [x] refresh USB D: (build_all THEN copy); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v2.98.0): full chain capture in tls.c (ALL certs) + embedded root CA store (e.g. ISRG
      Root X1) + walk leaf<-intermediate<-root verifying each link (RSA or ECDSA by sigalg) + wire
      into https_run_to -> LIVE "cert TRUSTED (chain verified to a trusted root)" vs example.com
