# Guardian Council — v3.00.0: authenticated HTTPS POST (the telemetry shape) + more roots

Move toward the real telemetry endpoint: an authenticated JSON POST (Bearer header + body) over
trusted TLS, plus broaden the embedded root store.

## Question
Can JS make an authenticated (custom-header) JSON POST to a real API, and can we broaden which live
public hosts chain-verify TRUSTED?

## Guardians

- **Architect** — custom headers without a new syscall: extend the `amnis://HOST/path#...` body
  encoding so `#<headers>\r\n\r\n<body>` carries extra header lines; https_run_to gains an xhdr param
  it emits before the trailing headers; fetch() builds it from opts.headers. The plain `#body` case
  (no \r\n\r\n) stays back-compat. VOTE: reuse the # convention, thread xhdr through https_req.

- **Sentinel** — verify the AUTH shape against a real echo API: postman-echo.com/post echoes the
  request headers + JSON body. If the response contains our Bearer token + body, the authenticated
  POST round-tripped. suite + boot_smoke green. VOTE: echo round-trip proof.

- **Scholar** — broaden trust by embedding the real roots common hosts chain to (GlobalSign for
  Google/jsonplaceholder, DigiCert, keep ISRG X1). HONEST: report which hosts verify TRUSTED vs not,
  and WHY. VOTE: embed + report truthfully.

- **Engineer** — FINDING (this turn): real modern chains use ECDSA-P384 intermediates (Let's Encrypt
  E-series E8, Google WE1/GTS Root R4). Our ECDSA verify is P-256 ONLY -> those links can't verify ->
  the hosts show "chain UNVERIFIED" even with the right root embedded. Only all-RSA chains (LE
  valid-isrgrootx1) verify TRUSTED. P-384 support is the next rung (generalize ec_p256 -> ec field
  sized by curve, or add a P-384 path). VOTE: ship the auth-POST + roots; scope P-384.

- **Pathfinder** — the authenticated trusted-TLS JSON POST IS the API-client shape (POST + Bearer +
  JSON body + JSON response). That capability landing is the milestone; full public chain-trust is
  gated on P-384, a clean next rung. VOTE: land it.

## Decision (5/5)
Add custom-header support (fetch opts.headers + #headers\r\n\r\nbody + https_run_to xhdr); verify an
authenticated POST to postman-echo (Bearer + body echoed). Embed GlobalSign + DigiCert roots.
HONEST: broader public chain-trust needs ECDSA-P384 (modern intermediates) -> docs/p384_plan.md, next
rung; only all-RSA chains verify TRUSTED today. Creed: v3.00.0 (no 6), guardian not daemon, prime in
spirit, light over evil.
