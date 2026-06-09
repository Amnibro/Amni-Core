# Guardian Council — v2.99.0: LIVE public-host chain trust to a real root CA

v2.98 verified a chain to our TEST root. This turn: a REAL public host, verified to a REAL,
widely-trusted root CA, live in-VM. The genuine "trusted HTTPS to the internet" milestone.

## Question
Can we embed a real public root and have a live public host verify TRUSTED, given the messiness of
public PKI (long chains, cross-signs, rotating intermediates)?

## Guardians

- **Architect** — pick a host with a SHORT, STABLE, all-RSA-SHA256 chain to a root we can obtain.
  valid-isrgrootx1.letsencrypt.org sends leaf <- YR2 <- Root YR (3 certs), all sha256WithRSAEncryption,
  chaining to ISRG Root X1 (RSA-4096, in every CA bundle). Our bignum (RNL=128) handles RSA-4096; our
  full-chain capture (up to 4) handles 3 certs. VOTE: target the LE ISRG-X1 test host.

- **Sentinel** — embed the REAL ISRG Root X1 (extracted from the system CA bundle) as a trusted root
  alongside the test roots. Make trust_roots an ARRAY the kernel iterates. Keep accepting un-embedded
  roots on host+date (we can't embed every CA) but print the honest chain verdict. boot_smoke + suite
  green. VOTE: real root embedded, honest non-embedded handling.

- **Scholar** — the verify must be REAL: the chain walk (leaf<-YR2<-RootYR<-ISRG-X1) includes an
  RSA-4096 signature verify (Root YR signed by ISRG X1). If it prints TRUSTED, that's a genuine
  cryptographic trust decision to a real root, not a string. Report the exact verdict + which host.
  VOTE: live verdict or it didn't happen.

- **Engineer** — extract ISRG X1 from the bundle -> DER -> xxd-i into trust_roots.h; the array drives
  https_run_to. Confirm the handshake completes with the LE host (TLS1.3 + our ciphers + X25519) and
  the chain capture grabs all 3 certs. Watch RSA-4096 verify time in-VM (one-time, ~seconds, within
  the fetch drain). VOTE: ship + verify live.

- **Pathfinder** — THIS is trusted HTTPS to the real internet: a from-scratch OS resolves a public
  name, completes TLS 1.3, and cryptographically verifies the cert chain to a real root with its own
  crypto. One step from a trusted authenticated API call (the telemetry endpoint). VOTE: land it.

## Decision (5/5)
Embed ISRG Root X1 (from the CA bundle) + test roots in a trust_roots array; iterate it in
https_run_to. Verify LIVE: valid-isrgrootx1.letsencrypt.org -> "cert ... -> TRUSTED (chain verified
to embedded root)". RESULT: chain=3, host=OK, dates=valid, TRUSTED, 200/4067 bytes. Creed: v2.99.0
(no 6), guardian not daemon, 17/prime in spirit, light over evil.
