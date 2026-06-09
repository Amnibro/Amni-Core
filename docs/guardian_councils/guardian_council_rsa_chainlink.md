# Guardian Council — v2.95.0: bignum RSA verify + real cert chain-link verification

The goal: cryptographically verify a cert chains to a trusted root (not just hostname+dates). Full
live trust is a multi-rung crypto effort; this turn delivers the GATING, REUSABLE, host-verified core.

## Question
What is the largest honestly-VERIFIABLE crypto rung toward chain trust this turn?

## Guardians

- **Architect** — the gating primitive is RSA signature verification (bignum modexp + PKCS1).
  Implement it standalone (rsa.c) over a fixed-width bignum (RNL=128 limbs = up to 4096-bit, so
  4096-bit roots like ISRG Root X1 fit). Left-to-right square-and-multiply modexp; bit-by-bit modular
  reduction (unambiguous). VOTE: build the primitive first.

- **Sentinel** — BIT-EXACT or it's broken (the lossless rule). Host-test vs a REAL openssl-generated
  RSA-2048 PKCS1-SHA256 signature (verify=1) + tamper-rejection (hash AND sig). Then test the FULL
  path on REAL certs: extract leaf TBS + signature + the CA's RSA pubkey via x509, SHA-256 the TBS,
  verify -> 1; tamper the TBS -> 0. Hermetic via embedded openssl-generated vectors. VOTE: real-cert
  host test or it didn't happen.

- **Scholar** — honest scope: the LIVE hosts (Cloudflare/GitHub/Google) use ECDSA-P256 certs, not
  RSA. So RSA verify (host-tested on real RSA certs) is a genuine milestone but can't yet show a LIVE
  "cert TRUSTED" against them -- that needs ECDSA-P256 (point math over the NIST prime). Document
  ECDSA + embedded-root-store + full-chain-capture + https_run_to wiring as the explicit next rungs.
  VOTE: ship RSA crypto verified, scope the rest in docs/cert_chain_plan.md.

- **Engineer** — x509 needs TBS/signatureValue/subjectPublicKeyInfo(RSA n,e) extraction (DER walk).
  Add amni_x509_tbs/_signature/_rsa_pubkey. Compile rsa.c into the kernel (build_efi OBJS + Makefile
  CORE_SRCS) so it's ready to wire. test_rsa + test_certlink in run_tests. VOTE: ship + suite-green.

- **Pathfinder** — cryptographic chain trust is the last cert-security piece before a fully-trusted
  authenticated API call. The RSA core + x509 extraction are reused by the eventual ECDSA path
  (same parsing, different sig math). VOTE: land the verified core now.

## Decision (5/5)
Ship rsa.c (bignum modexp + RSA-PKCS1-SHA256 verify) host-tested vs a real openssl sig + tamper; add
x509 TBS/sig/RSA-pubkey extraction; host-test a REAL RSA cert chain-link (leaf signed-by CA);
compile rsa.c into the kernel. Scope ECDSA-P256 + embedded roots + full chain capture + live wiring
in docs/cert_chain_plan.md. Creed: v2.95.0 (no 6), guardian not daemon, 17/prime in spirit, light
over evil.
