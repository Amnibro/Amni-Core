# Guardian Council — v2.89.0: HTTPS POST (method + body) from JavaScript

v2.88.0 gave JS a TLS 1.3 GET. The literal "talk to an API" shape is a **POST with a JSON body**
— request method, Content-Type/Content-Length headers, and a body, then read the response. This
is the exact mechanism a JS client uses to hit a real API endpoint on the maintainer's subscription.

## Question
How does a JS program supply a POST method + body through `std.open()` (which only passes a path
string), without forking the TLS code or a second syscall surface?

## Guardians

- **Architect** — `https_run_to` already builds the request inline. *Extend* it with
  `(method, body, bodylen)` params: GET when no body, POST with Content-Type/Content-Length + body
  when present. The terminal wrapper becomes `https_run_to("GET",0,0,0,0,0)`. `amni_net_https_fetch`
  generalizes to `amni_net_https_req(...,method,body,bodylen,...)`. One request builder, two verbs.
  VOTE: extend, don't fork.

- **Sentinel** — JS-callable surface must ride the existing `std.open()` path. Encode the body in
  the URL after a `#`: `amnis://HOST:443/path#<body>` → presence of `#` flips GET→POST, the rest is
  the raw body. No new syscall, no new std binding, no boot-path touch. boot_smoke stays green.
  VOTE: `#body` convention — minimal, additive, reuses the read-whole-file fd.

- **Scholar** — verification must be a true ROUND-TRIP, not just "got 200". Use an independent
  server that echoes the posted body back so we assert the bytes survived encrypt→decrypt both ways.
  A Python `http.server` + `ssl` `do_POST` that returns the body is perfect and independent of our
  own openssl. Report exactly where it stops if the echo doesn't match. VOTE: echo round-trip or it
  didn't happen.

- **Engineer** — bump the request buffer (req[640]/rec[800]) so a small JSON body + headers fit one
  TLS record; bound the body copy honestly (note the cap). Reuse the v2.88 ARP+TCP+gFetch* setup
  verbatim. Test: Python TLS-1.3 echo at 10.0.2.2:8443 (SLIRP); our client only offers
  ChaCha20-Poly1305/TLS1.3 so the server must negotiate it. VOTE: ship + verify the echo.

- **Pathfinder** — this is the last syscall-level piece before a JS `fetch()` helper can POST to a
  real API. After: cert verification + DNS-by-name so `amnis://api.host/` works by name. VOTE:
  land the POST round-trip now.

## Decision (5/5)
Extend `https_run_to(method,body,bodylen,out,cap,len)`; generalize `amni_net_https_req`; rename the
ctx fn-ptr `https_fetch`→`https_req`; in the `amnis://` scheme, a `#` after the path = POST with the
trailing raw body. Verify a JS program POSTing a JSON body and reading the echoed body back from an
independent Python TLS 1.3 server. DNS-by-name + cert verification = next rungs. Creed: v2.89.0
(no 6), guardian not daemon, prime (17) in spirit, light over evil.
