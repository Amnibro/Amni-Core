# Guardian Council — v2.97.0: ECDSA-P256 verify + real ECDSA cert chain-link

v2.95 gave RSA chain-link verify (host-tested). But the LIVE hosts (Cloudflare, GitHub/Sectigo,
Google/WE1) use ECDSA-P256 certs. This turn implements P-256 ECDSA verify so those real chains can
be cryptographically checked.

## Question
Can we implement NIST P-256 ECDSA signature verification bit-exact and prove it on a real ECDSA
cert link?

## Guardians

- **Architect** — implement P-256 from scratch (src/kernel/ec_p256.c): generic 256-bit modular
  arithmetic (add/sub/mul-with-bit-by-bit-reduce/inv-via-Fermat) over a passed modulus (p or n),
  Jacobian point double (dbl-2001-b, a=-3) + add (add-2007-bl, with equal-x/infinity edge cases),
  scalar mul (double-and-add), and ECDSA verify (w=s^-1; u1=z*w; u2=r*w; R=u1*G+u2*Q; Rx mod n==r).
  VOTE: clean generic-modulus arithmetic, one-time-per-verify perf is fine.

- **Sentinel** — BIT-EXACT or it's broken. Host-test vs a REAL openssl ECDSA-P256-SHA256 signature
  (verify=1) + reject tampered hash, tampered s, wrong pubkey. Then a REAL ECDSA cert link. boot_smoke
  + suite stay green. VOTE: real-vector host test.

- **Scholar** — this is the gate to LIVE cert trust: with both RSA (v2.95) and ECDSA-P256 (now), we
  can verify essentially any real CA cert link. The remaining LIVE wiring (full chain capture +
  embedded roots + chain walk + https_run_to) is the integration rung -- scope it honestly. VOTE:
  land the ECDSA crypto + cert-link, scope the live wiring.

- **Engineer** — x509 needs EC pubkey extraction (04||X||Y from SPKI BIT STRING) + ECDSA sig parse
  (r,s from the SEQUENCE in signatureValue). Reuse the SPKI navigation. Compile ec_p256.c into the
  kernel (build_efi + Makefile). test_ecdsa + test_eccertlink in run_tests. VOTE: ship + suite-green.

- **Pathfinder** — ECDSA-P256 is THE algorithm the real internet uses for certs now. With it
  host-verified on real certs, Amni-Core is one integration rung (chain walk + roots) from a fully
  trusted live cert check against Cloudflare/GitHub/Google. VOTE: land it.

## Decision (5/5)
Implement ec_p256.c (P-256 field+point math + ECDSA verify), host-test vs a real openssl ECDSA sig +
tamper; add x509 EC-pubkey + ECDSA-sig extraction; host-test a REAL ECDSA CA->leaf chain link;
compile into the kernel. Live wiring (full chain capture + embedded root store + chain walk +
https_run_to) = next rung (docs/cert_chain_plan.md). Creed: v2.97.0 (skipped 2.96, has a 6), guardian
not daemon, 17/prime in spirit, light over evil.
