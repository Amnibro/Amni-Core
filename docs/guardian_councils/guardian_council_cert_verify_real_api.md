# Guardian Council — v2.91.0: cert verification + a REAL public HTTPS API call from JS

Big bundle: (A) capture + verify the server certificate, and (B) make a JS program call a REAL
public HTTPS API by name over our own TLS stack. Together this proves the network stack works
against the real internet, not just local test servers.

## Question
Can our minimal TLS 1.3 (ChaCha20-only) client negotiate with real public CDNs, and can we parse +
hostname-verify a real CA-issued cert?

## Guardians

- **Architect** — the handshake already walks the encrypted handshake messages but discards the
  Certificate (type 11). Capture the leaf DER into the ctx there (g_tls_hs is 36KB, holds a full
  chain). x509.c already parses CN/issuer/validity — extend it to pull subjectAltName dNSNames
  (real certs put the hostname in SANs, not CN). Add a pure `amni_x509_host_matches` (CN + wildcard
  SAN). Verify report-only in https_run_to. VOTE: reuse x509.c, extend with SANs.

- **Sentinel** — report-only first (don't fail-closed yet): we have no embedded CA set or trusted
  clock, so chain-trust + expiry-vs-now aren't done. Print `[tls] cert CN=.. issuer=.. SANs=N
  host-match=Y/N (chain-trust pending)` honestly. Hostname match IS a real, useful check even
  without chain trust. boot_smoke stays green; x509.c is added to the kernel build. VOTE: honest
  report-only, fail-closed is the next rung.

- **Scholar** — verify against REAL hosts. Cloudflare fronts example.com + jsonplaceholder and
  supports TLS1.3 + X25519 + ChaCha20 + ECDSA-P256 (all in our ClientHello), so they should
  negotiate. Try several (example.com, jsonplaceholder JSON, api.github.com) and report EXACTLY
  which negotiates and which fails — a failure is an honest finding (documents the TLS gap). VOTE:
  multi-host probe, report all outcomes.

- **Engineer** — found a real bug: a FIXED source port (49234) collides on the 4-tuple for rapid
  successive connections (the 4th handshake to the same host fails in TIME_WAIT). Rotate the source
  port per connection (49152..65535). Host-test the pure host-match logic (test_x509). VOTE: ship +
  fix the port collision.

- **Pathfinder** — this is the proof the whole net stack reaches the real internet securely. A JS
  program calling a real JSON API by name, with cert verification, is one embedded-CA-set away from
  trusting a real API endpoint (Anthropic's). VOTE: land it.

## Decision (5/5)
Capture the leaf cert in the handshake; extend x509 with SAN extraction + a pure host-match; verify
report-only in https_run_to (print CN/issuer/SAN/host-match); rotate the source port; jsapi.js calls
real public HTTPS APIs by name. Verify live against Cloudflare-fronted hosts + report the GitHub
gap. Fail-closed chain-trust (embedded CA set + trusted clock) = next rung. Creed: v2.91.0 (no 6),
guardian not daemon, 17/prime in spirit, light over evil.
