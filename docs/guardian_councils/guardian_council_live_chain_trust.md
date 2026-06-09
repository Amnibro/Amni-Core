# Guardian Council — v2.98.0: LIVE chain-to-trusted-root verification (it all comes together)

Six turns of crypto (bignum RSA verify, ECDSA-P256, x509 extraction, AES-GCM, TLS) converge: an
in-VM TLS connection's server cert is now cryptographically verified to a trusted embedded root.

## Question
Can we wire the verified chain-walk into the live TLS path and show an in-VM "cert TRUSTED"?

## Guardians

- **Architect** — new src/kernel/certverify.c: amni_cert_verify_chain walks leaf..top, verifying each
  link with RSA or ECDSA (picked by the cert's signatureAlgorithm OID via amni_x509_sigalg), then
  requires the top to be signed by an embedded trusted root; enforces leaf hostname + all dates. tls.c
  captures the FULL Certificate chain (up to 4 certs) into the ctx, not just the leaf. VOTE: clean
  chain abstraction.

- **Sentinel** — host-test the chain walk FIRST (test_chain.c): RSA chain->root=1, ECDSA chain->root=1,
  wrong-root=0 (both ways), wrong-host=0, expired=0. Only then wire live. Don't break live public hosts
  (example.com chains to a real root we don't embed yet) -> KEEP accepting on hostname+date, just PRINT
  the honest chain status (TRUSTED / accepted-chain-unverified / REJECTED). boot_smoke green. VOTE: safe.

- **Scholar** — the embedded roots this turn are our TEST CAs (build/rsakat + build/eckat), so the LIVE
  proof is controlled + honest: serve our test leaf, embed its CA -> in-VM "TRUSTED". The verify
  ALGORITHM is the milestone; shipping real public roots (Let's Encrypt etc.) is just DATA, a follow-on.
  VOTE: controlled live proof + document the public-root follow-on.

- **Engineer** — embed roots via xxd -i'd DER (trust_roots.h). https_run_to builds the chain from
  ctx->server_chain + calls amni_cert_verify_chain with the embedded roots, host=NULL for IP-literal
  connections (matches the ip-skip policy). certverify.c into the kernel build. VOTE: ship + verify live.

- **Pathfinder** — this is the security capstone: Amni-Core can now establish a CRYPTOGRAPHICALLY
  TRUSTED TLS connection (cert chain verified to a root) entirely with its own from-scratch crypto.
  With real public roots embedded, it can trust a real API endpoint. VOTE: land it.

## Decision (5/5)
certverify.c (chain walk, RSA/ECDSA by sigalg, host+dates, to-embedded-root); full chain capture in
tls.c; embedded test roots (trust_roots.h); wire into https_run_to (print TRUSTED/accepted/REJECTED).
Host-test test_chain (6 cases) + LIVE in-VM: serve the test leaf -> "cert TRUSTED (chain verified to
embedded root)". Real public roots = follow-on data. Creed: v2.98.0 (no 6), guardian not daemon,
17/prime in spirit, light over evil.
