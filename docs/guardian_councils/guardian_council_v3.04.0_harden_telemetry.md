# Guardian Council — v3.04.0 Deterministic fail-closed negative + larger responses + continuous telemetry

**Task:** (A) Close the v3.03 honesty gap with a DETERMINISTIC same-run fail-closed negative using a LOCAL TLS server with a fresh self-signed (untrusted) cert; (B) raise the HTTPS response cap (EFI_WCAP 64KB->256KB) and verify a 100KB response arrives complete; (C) a continuous telemetry-heartbeat demo over fail-closed apiPost.

## Architect
A local `tls_echo_server.py` with the untrusted self-signed cert + a new `/big` path (exact-size body + Content-Length) does double duty: deterministic untrusted-cert negative AND a clean large-response source. Reusing existing infra (qtrust pattern, SLIRP 10.0.2.2) keeps it tidy. **Approve.**

## Sentinel
The negative is only valid if the `[tls] cert CN=... -> REJECTED (fail-closed)` line PRINTS (cert received) AND the same host with no requireTrust succeeds (control). A local server I control guarantees the handshake completes, unlike flaky badssl. That makes it the rock-solid same-run proof. **Approve.**

## Scholar
Self-signed cert => chain of 1; `amni_cert_verify_chain` checks chain[0] signed-by an embedded root => fails => UNVERIFIED. VM connects by IP (10.0.2.2) => host=ip-skip (no hostname constraint), dates valid (fresh) => the ONLY reason to reject is trust = exactly what requireTrust enforces. **Approve.**

## Engineer
EFI_WCAP is an mmap byte count (must stay 4KB-aligned): 256*1024 = 262144 = 64 pages, fine; raises both HTTPS + tcp_fetch response caps. Pure data/JS/script changes otherwise; suite stays 5399/0, boot_smoke green. 100KB < 256KB so the /big body fits with header overhead. **Approve.**

## Pathfinder
The heartbeat (N>=3 structured POSTs over fail-closed apiPost) is the literal continuous "WITH TELEMETRY" shape — the thing the north star names. Larger responses make a real Claude 200 fit. Both are direct steps toward Claude-on-Amni-Core. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: untrusted local server (jsuntrust.js [1] reject [2] accept [3] 100KB complete) + heartbeat (jsheartbeat.js 3/3) + EFI_WCAP 256KB.
