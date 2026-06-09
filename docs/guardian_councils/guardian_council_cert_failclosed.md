# Guardian Council — v2.92.0: trusted clock + FAIL-CLOSED cert validation (+ AES-GCM scoping)

v2.91 verified certs report-only. Now make it real: a trusted clock + fail-closed rejection of
expired / hostname-mismatched certs. Also scope the AES-128-GCM cipher rung honestly.

## Question
How do we get a trustworthy current time, and fail-closed without breaking local IP-literal tests?
Is AES-128-GCM feasible this turn?

## Guardians

- **Architect** — the OS already has a real wall clock via UEFI RuntimeServices `gRT->get_time`
  (cleaner than poking CMOS 0x70/0x71). Extract a pure `amni_x509_epoch_ms()` from the x509 UTCTIME
  parser (host-testable), use it for both cert dates and `now`. VOTE: reuse gRT + a shared epoch
  converter.

- **Sentinel** — fail-closed must not break our own local echo tests (they connect by IP to a
  CN=localhost cert -> hostname can't match). Policy: enforce HOSTNAME only for NAMED hosts (IP
  literals skip, `host=ip-skip`); enforce DATES always, but only when the clock looks sane
  (year>=2020) so a bogus VM clock can't false-reject. boot_smoke stays green. VOTE: named-host
  hostname + sane-clock dates, fail-closed.

- **Scholar** — prove BOTH directions: valid real certs (Cloudflare/Google) ACCEPTED, and an
  EXPIRED cert REJECTED. Use a local Python TLS echo serving an openssl-minted expired cert
  (notAfter 2020) -> the 2026 clock must reject it. Report the exact `[tls]` line. VOTE: positive +
  negative live proof.

- **Engineer** — host-test the epoch converter (1970/2000/2026/leap-year + ordering). Note the
  local TLS handshake is occasionally flaky (known) -> the negative test retries. AES-128-GCM:
  the in-tree "AES-256-CTR" is a SHA-256 SIMULATION (not real AES) -> GitHub-class hosts can't be
  reached without real AES+GHASH+GCM. That's a dedicated rung; do it RIGHT next turn with NIST
  vectors, don't half-ship. VOTE: ship (A), scope (B) in docs/aes_gcm_plan.md.

- **Pathfinder** — fail-closed validation is the security backbone: our HTTPS now actually rejects
  bad certs. Chain-to-CA-root signature verification (embed roots + ECDSA/RSA verify) + AES-GCM are
  the next rungs toward trusting a real authenticated API endpoint. VOTE: land (A).

## Decision (5/5)
gRT clock + `amni_x509_epoch_ms` (host-tested); https_run_to fail-closes on expired dates (sane
clock) or named-host mismatch, report-only/ip-skip for IP literals; verify valid-accepted +
expired-rejected live. AES-128-GCM = next dedicated rung (real AES+GHASH+GCM, NIST-vector tested),
scoped in docs/aes_gcm_plan.md (in-tree AES is a simulation). Creed: v2.92.0 (no 6), guardian not
daemon, 17/prime in spirit, light over evil.
