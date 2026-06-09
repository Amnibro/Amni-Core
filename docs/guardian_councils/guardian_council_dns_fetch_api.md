# Guardian Council — v2.90.0: DNS-by-name + a JS fetch() API (the full by-name stack)

Bigger move (the maintainer asked for larger steps): land THREE rungs at once — (a) resolve a hostname,
(b) fetch a real public site by name over the OS's own stack, (c) a clean JS `fetch(url,opts)` API
that composes GET/POST over http/https. Together = the literal mechanism a JS client uses to call
a real API endpoint by name.

## Question
How do we resolve a hostname synchronously inside a blocking Linux guest, and give JS a real
fetch() without forking the request paths?

## Guardians

- **Architect** — the OS already has DNS (dns_build_query + net_send_udp + net_check_dns, driven by
  coop_fetch_tick). Mirror that into a synchronous `amni_net_dns_resolve(host,out_ip)` exactly like
  `amni_net_tcp_fetch` mirrors the TCP path: ARP the gateway, send the query, poll net_check_dns
  with stall_ms + a timeout, retransmit a few times. In the `amni://`/`amnis://` schemes, detect a
  non-numeric host → call dns_resolve, keep the name for Host/SNI. VOTE: reuse the proven helpers.

- **Sentinel** — pure-additive: one ctx fn-ptr (dns_resolve), name-detection in two existing scheme
  branches, real Host header (was hardcoded "amni"). No boot-path/substrate/kgo touch. boot_smoke
  stays green. The resolver prints `[dns] host -> ip` to serial so resolution is verifiable even if
  the later TCP fails. VOTE: safe + honest-diagnostic.

- **Scholar** — verify against a REAL public name (example.com) since SLIRP's DNS (10.0.2.3)
  resolves real names and SLIRP NATs the fetch out to the host's internet. Assert "Example Domain"
  in the body. Report the resolved IP. If DNS or the fetch fails, the [dns] trace shows exactly
  where. VOTE: real-internet round-trip or it didn't happen.

- **Engineer** — also add `#body`→POST to the plain `amni://` branch so the fetch() helper is
  uniform across http/https (req[640] sized). The JS `fetch(url,opts)` maps http→amni / https→amnis,
  appends `#body` for non-GET, parses the response into {status, headers, body, json()} — zero new
  syscalls, rides std.open. Demo BOTH a GET-by-name and a POST through fetch(). VOTE: ship the API.

- **Pathfinder** — this is the last addressing piece before hitting `api.host` by name. After:
  cert-chain verification so HTTPS-by-name to a public API is trustworthy, then a real API call.
  VOTE: land the by-name stack now.

## Decision (5/5)
Add `amni_net_dns_resolve` (sync, serial-traced); wire `ctx->dns_resolve`; name-detection + resolve
in both schemes with the real host as Host/SNI; `#body`→POST on `amni://` too; a JS `fetch()` helper
module + a combined demo (GET example.com by name + POST to the TLS echo). Verify the real-internet
round-trip. Cert verification = next rung. Creed: v2.90.0 (no 6), guardian not daemon, 17/prime in
spirit, light over evil.
