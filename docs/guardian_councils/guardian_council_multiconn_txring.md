# Guardian Council — v2.94.0: GitHub reached via JS + the multi-connection TX-ring fix

The mission was "make GitHub-class hosts negotiate." The investigation flipped the assumption.

## What we found
- openssl s_client mimicking our EXACT client (x25519-only, AES-128-GCM, TLS1.3) negotiates with
  api.github.com cleanly -- NO HelloRetryRequest, NO P-256 demand. So the cipher/group/ALPN were
  NEVER the problem.
- The terminal `fetch https://api.github.com/` WORKED (HTTP/1.1 200 + 2262 bytes of JSON).
- `jsgh.js` (GitHub alone, JS path) WORKED (200, Sectigo *.github.com cert, AES-128-GCM) -> AES-GCM
  (v2.93) is exactly what unlocked GitHub.
- The real bug: the 3rd consecutive HTTPS connection in a single program FAILED, regardless of host
  (reorder proved it's positional, not host-specific), and survived a RX drain + 3x retry.

## Root cause (Engineer)
`net_send` called `gSNP->transmit()` but NEVER reclaimed completed TX buffers. UEFI SNP queues
transmits asynchronously; you must poll `get_status(&intr, &txbuf)` to recycle them. After ~2
connections' worth of packets the TX ring fills and `transmit()` starts failing -> the 3rd
connection's SYN never goes out -> handshake fails. A genuine, fundamental networking bug.

## Guardians
- **Architect** — fix at the source: `net_tx_reclaim()` drains completed TX buffers via get_status
  before every transmit; retry once (draining harder) if transmit still fails. VOTE: fix net_send.
- **Sentinel** — net_send is used by ALL networking; verify boot_smoke + suite stay green + the live
  multi-fetch works. Additive only. VOTE: safe.
- **Scholar** — prove it: jsapi.js fetching 3 real hosts (GitHub + 2 Cloudflare) in one run must ALL
  return 200. Reorder to confirm position-independence. VOTE: 3/3 live or it's not fixed.
- **Engineer** — also keep the RX drain (net_drain_rx before each connection) + fetch() retry as
  defense-in-depth. VOTE: ship all three.
- **Pathfinder** — multi-connection reliability is REQUIRED for a real telemetry client (it makes
  many API calls). This unblocks that. VOTE: land it.

## Decision (5/5)
Fix net_send to recycle SNP TX buffers (net_tx_reclaim + retry); keep RX drain + fetch() retry.
Verify jsapi.js gets GitHub + example.com + jsonplaceholder all 200 in one run. The "GitHub gap" was
the TX ring, not the cipher -- AES-GCM already unlocked it. Creed: v2.94.0 (no 6), guardian not
daemon, 17/prime in spirit, light over evil.
