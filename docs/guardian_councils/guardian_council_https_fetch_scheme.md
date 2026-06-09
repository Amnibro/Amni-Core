# Guardian Council — v2.88.0: HTTPS over TLS to a PROGRAM (amnis:// open scheme)

The telemetry rung. A JS program already fetches plain HTTP via `open("amni://IP:PORT/path")`
(v2.87.0). The OS terminal `fetch https://` already does a real TLS 1.3 handshake (v2.42.0,
`https_run`). Now bridge the two: expose synchronous HTTPS to a *program* so JS can fetch over
TLS — the path that eventually POSTs to a real API on the maintainer's subscription.

## Question
How do we give a program synchronous HTTPS without forking the TLS code or disturbing the
existing terminal `fetch https://` (which writes its decrypt to the screen)?

## Guardians

- **Architect** — `https_run()` already drives the whole handshake but writes appdata to the
  terminal. Don't fork it. *Extend* into `https_run_to(out,outcap,outlen)`: out==0 keeps the
  exact terminal behavior; out!=0 copies decrypted appdata to a buffer. `https_run()` becomes a
  one-line wrapper `https_run_to(0,0,0)`. One code path, two sinks. VOTE: extend, never duplicate.

- **Sentinel** — pure-additive: a new ctx fn-ptr (`https_fetch`) + a new `amnis://` branch in
  efi_sys_open. Touches NO boot path, NO substrate, NO kgo. The terminal command keeps identical
  output (out==0). boot_smoke MUST stay green. VOTE: safe.

- **Scholar** — TLS is the hardest rung. On stall, report which step (`[https] handshake FAILED`
  already prints how far over serial). Return a DISTINCT -5 for a TLS failure so the program gets
  a real errno (mapped to -71 ECOMM), not a generic EIO. Cert is NOT verified — say so. VOTE:
  instrument failures; never claim TLS works until appdata bytes decrypt.

- **Engineer** — reuse the gFetch*/gHttps* globals exactly as coop_fetch_tick does at SYN-ACK:
  set gFetchIp/gFetchMac/gFetchSp/gFetchDport + gHttpsSeq/gHttpsAck + reset gHttpsRxHead/Tail,
  then `https_run_to(out,cap,&len)`. Distinct source-seq base (0x71C0) so a back-to-back plain+TLS
  fetch can't alias. Test target: host `openssl s_server -tls1_3 -ciphersuites
  TLS_CHACHA20_POLY1305_SHA256 -HTTP` (the one suite our stack speaks) at 10.0.2.2 via SLIRP.
  VOTE: ship + verify live.

- **Pathfinder** — north star is Claude on the subscription; HTTPS is the gate to any real API.
  Land GET-over-TLS-to-a-program now; DNS-by-name + POST-with-body are the very next rungs —
  note them, don't cram. VOTE: smallest honest TLS milestone this pass.

## Decision (5/5)
Extend `https_run` → `https_run_to`; add `amni_net_https_fetch` (sync ARP+TCP then TLS via
`https_run_to`); wire `ctx->https_fetch`; add the `amnis://HOST:443/path` scheme (HOST string =
SNI, dotted-decimal IP for now, port default 443). Verify a JS program (`jshttps.js`) fetching
over real TLS from a host `openssl s_server`. Report exactly where TLS stops if it doesn't
complete. DNS-by-name + POST = next rungs. Creed: v2.88.0 (no 6), guardian not daemon, light
over evil, 17/prime in spirit.
