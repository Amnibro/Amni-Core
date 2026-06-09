# Checklist — Amni-Layer/Linux: bignum RSA verify + real cert chain-link verification v2.95.0

- [x] Guardian council (guardian_council_rsa_chainlink.md) + backups (*.v2.95.0.bak)
- [x] NEW src/kernel/rsa.c + include/amni_core/rsa.h: fixed-width bignum (RNL=128 limbs, up to
      4096-bit) + left-to-right square-and-multiply modexp + bit-by-bit modular reduction;
      amni_rsa_pkcs1_sha256_verify(n,e,sig,hash) = s^e mod n + EMSA-PKCS1-v1.5 check vs SHA-256
      DigestInfo
- [x] HOST-TEST tests/test_rsa.c -- bit-exact vs a REAL openssl RSA-2048 PKCS1-SHA256 signature
      (verify=1) + tampered-hash rejected + tampered-sig rejected. ALL PASS.
- [x] x509.c: amni_x509_tbs (signed TBSCertificate) + amni_x509_signature (signatureValue) +
      amni_x509_rsa_pubkey (modulus+exponent from subjectPublicKeyInfo); declared in x509.h
- [x] HOST-TEST tests/test_certlink.c -- REAL cert chain-link: parse openssl leaf (TBS+sig) + CA
      (RSA pubkey), SHA-256 the TBS, amni_rsa_pkcs1_sha256_verify -> 1; tamper TBS -> 0. ALL PASS.
      (leaf signed-by CA, both real openssl RSA-2048 certs, verified by OUR code.)
- [x] kernel build: kernel/rsa in build_efi.sh OBJS + Makefile CORE_SRCS; test_rsa + test_certlink
      in run_tests
- [x] build_efi OK (BOOTX64.EFI 606720 bytes); run_tests green (5399 + test_rsa + test_certlink +
      test_aesgcm + test_x509 + ALL groups); boot_smoke PASS (4/4)
- [x] docs/cert_chain_plan.md: full plan -- RSA core DONE; ECDSA-P256 + full chain capture + embedded
      root store + https_run_to wiring = next rungs (live hosts are ECDSA, so live "cert TRUSTED"
      needs ECDSA-P256)
- [x] changelog + architecture-map + memory; engineering build v2.95.0 (OS v0.17.0)
- [x] refresh USB D: (BOOTX64); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v2.97.0): ECDSA-P256-SHA256 verify (NIST P-256 point math, host-tested vs a real ECDSA
      cert link) -> the gate to LIVE "cert TRUSTED"; then full chain capture + embedded roots +
      https_run_to wiring -> fully trusted certs -> a real authenticated API call from JS
