# Node gap survey — from QuickJS today to Claude Code on Amni-Core (2026-06-09)

## Where we are
The Linux personality runs a **real JavaScript runtime** (QuickJS, static-musl, ~6.8 MB): compute,
ES modules, `std`/`os` modules, async event loop (`os.setTimeout` via `js_std_loop`), real file I/O,
multi-module applications, and now a **CLI that reads `scriptArgs`** (`linux qjs -m jscli.js add 17 136`
→ 153). The kernel surface (~46 Linux syscalls) already includes the hard parts of libuv's model:
real pthreads (deferred clone + futex), epoll readiness, eventfd, pipe, timers.

## What real Node (and therefore Claude Code, a Node CLI) needs beyond this
1. **V8** (not QuickJS). Node embeds V8 — a JIT C++ engine. V8 needs `mmap` with **PROT_EXEC** for
   JIT codegen (we accept mmap but ignore PROT; would need executable, writable pages), plus a large
   C++ runtime. QuickJS is a bytecode interpreter (no JIT) — great, but not API-compatible with Node.
2. **libuv** — we already have the primitives (epoll/eventfd/pipe/threads/timers). Mostly reachable.
3. **Networking** — Node `net`/`tls`/`http` need **socket syscalls**: `socket(41)`, `connect(42)`,
   `bind(49)`, `sendto(44)`/`recvfrom(45)` (or send/recv), `setsockopt`, `getaddrinfo`(userspace).
   **We have a full in-kernel DNS→TCP→TLS 1.3 stack** (used by the OS web fetch + HTTPS) — it is NOT
   yet exposed to the Linux personality as fd-backed sockets.
4. **crypto** — Node uses OpenSSL; we have our own ChaCha20-Poly1305/X25519/TLS in-kernel + getrandom.
5. Misc syscalls Node hits: more of `clone`/`futex` edge cases, `getrandom`(have), `clock_*`(have),
   `pipe2`(have), `eventfd2`(have), `epoll_*`(have), `statx`, `readlinkat`, `prlimit64`(have).

## Path options
- **(i) Build Node from source (static-musl).** Most faithful (runs Claude Code as-is) but the biggest
  climb: V8 + a huge C++ build (python/ninja toolchain, hours), then the PROT_EXEC/JIT mmap work.
- **(ii) A lighter Node-compatible runtime.** **txiki.js (tjs)** is literally QuickJS + libuv + a
  Node-ish API — we already have QuickJS *and* the libuv primitives, so this is far more tractable as
  a bridge than full Node. Won't run Claude Code unmodified, but proves the model.
- **(iii) Expose our TLS/net stack to the Linux personality as socket syscalls.** Route
  `socket/connect/send/recv` through the existing in-kernel DNS→TCP→TLS stack so a **JS program can
  make a real HTTPS request** from Amni-Core. This is the **most valuable next direction**: it is the
  literal enabler of the north star — "Claude running ON the OS WITH TELEMETRY" — because it lets a JS
  program POST to an API and read the response (the foundation of telemetry + an agent loop), and it
  reuses crypto/net we already built + verified.

## Recommendation (aim the next iterations)
Pursue **(iii) socket syscalls backed by our in-kernel TCP/TLS** → a tiny JS (or C) HTTPS client on
Amni-Core that fetches a real URL → then layer a JS `fetch`-like helper. That delivers concrete
north-star value (JS on Amni-Core talking to the network/an API) on top of work we've already
verified, far sooner than full Node. Keep QuickJS as the JS engine; revisit (i)/(ii) once networking
+ a richer JS std are proven.
