# Node arc — running REAL Claude Code on Amni-Core (on the maintainer's subscription)

**Direction (the maintainer, 2026-06-09):** the x-api-key Claude chat (v3.02–v3.18) is the trusted-transport FOUNDATION, not the goal. The goal is the **actual Claude Code app (Node.js CLI) running on Amni-Core**, authenticating with **the maintainer's subscription** (Claude Code's own OAuth login) — **not** pay-as-you-go API keys. We run the *real app*; we do **not** reimplement the subscription protocol.

## Why Node
Claude Code is a Node.js CLI (distributed as JS, needs Node ≥18). To run it we need a real **Node runtime (V8 + libuv + Node API surface)** on the Linux personality. Claude Code then does its own subscription auth.

## Foundation already in place
- Linux personality runs **real static-musl ELFs** (QuickJS, a full JS engine, runs via `linux qjs`).
- From-scratch DNS + TCP + TLS 1.3 + crypto; epoll/eventfd/pipe/timers; deferred clone threads + futex; ~48 syscalls; file I/O; getrandom; clock_gettime; uname.

## Rungs (in order)
1. **Raw POSIX TCP sockets** (`socket`/`connect`/`send`/`recv`/`close`) backed by the in-kernel TCP — Node does its own networking over real sockets. **← v3.19.0 (this rung):** single active socket, synchronous (pumps the net loop like tcp_fetch). DONE/verifying via `programs/linuxsock.c` raw-socket HTTP GET.
   - Follow-ups: multiple concurrent sockets (per-fd state table), non-blocking + O_NONBLOCK + integrate with epoll for libuv, getaddrinfo (or DNS via our resolver), `getpeername`/`getsockname`.
   - **← v3.21.0 (libuv-readiness rung): DONE/VERIFIED.** Replaced the single `gSock` with `gSocks[8]` (per-slot state + RX buffer) driven by one demuxing pump (`net_sock_demux` routes each packet to its owning slot by 4-tuple, ACKs in-order). `O_NONBLOCK` honored via `fcntl(F_SETFL)` and `SOCK_NONBLOCK` at `socket()` → `recv` returns `-EAGAIN(-11)` instead of blocking. `epoll_wait` reports `EPOLLIN` for socket fds (`efi_fd_readable` → `tcp_poll`). Verified live (`scripts/qpoll.ps1`, `programs/linuxpoll.c`): 2 non-blocking sockets, both `epoll_ctl ADD`'d, immediate `recv` → `-EAGAIN`, then epoll fired EPOLLIN 6×, **both sockets delivered 1292 bytes concurrently** over the in-kernel TCP. Still open: getaddrinfo, getpeername/getsockname.
2. **Executable-page `mmap`** for V8 JIT. **DONE/VERIFIED (v3.20.0):** `programs/linuxjit.c` mmap'd a R|W|X page, wrote `mov eax,17; ret`, called it → returned 17. UEFI boot-services memory is identity-mapped with no NX, so `efi_sys_mmap`'s `EfiLoaderData` pages are already executable — **V8 JIT codegen is feasible, NO `node --jitless` needed.** No kernel change required.
3. **Obtain/build a static-musl Node.** The big climb: V8 is a huge C++ build (python+ninja, hours, ~10GB). Options: cross-build static musl Node via zig/clang, or a prebuilt static musl Node. Until then, gap-probe with smaller V8/Node test binaries.
4. **libuv** — primitives exist (epoll/eventfd/pipe/timers/threads); wire what real libuv hits (uv__io poll, signalfd, etc.). **Core event-loop substrate landed (v3.21.0):** non-blocking fds + epoll readiness on sockets + many concurrent sockets — exactly what `uv__io_poll` drives. Remaining libuv touchpoints: signalfd, `accept4`, `eventfd` edge cases, `pipe2`, timerfd, and getaddrinfo via our DNS.
5. **Node's crypto/TLS** — Node bundles its own OpenSSL/BoringSSL; runs over our raw TCP sockets (it does TLS itself). Needs entropy (getrandom — have).
6. **TUI + login** — raw terminal mode (termios/ioctl TCGETS/TCSETS), ANSI; Claude Code's device-code/`--print` non-interactive login flow so the subscription auth completes.
7. **Run real Claude Code** → it logs into the subscription itself → Claude on Amni-Core, no pay-as-you-go.

## Honest status
This is a multi-iteration climb with quiet substrate stretches before Node starts. Every rung reports exactly what it achieves; nothing is faked. Foundation is real, so it's a climb, not a wall.
