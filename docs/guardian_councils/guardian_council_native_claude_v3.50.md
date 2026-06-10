# Guardian Council — v3.50.0: reach (or precisely locate) Claude Code's version output

**Question:** native 242MB Claude Code LOADS + ld.so relocates + Bun runtime EXECUTES (v3.49), but the version string `2.1.170 (Claude Code)` has not appeared in the ~200s window. Is Bun init merely slow under TCG, or blocked on a syscall/feature we mishandle? How do we tell — without the 21MB full-trace that itself slows TCG and hides the answer?

- **Architect:** The diagnostic must not perturb what it measures. A full per-syscall trace emits 21MB and slows TCG so much that "no version in 200s" becomes self-inflicted. Build a *sampling* heartbeat instead: a ring of the last 32 syscall numbers + a monotonic counter, one compact line every N syscalls. Forward-moving counter = progress; frozen counter mid-drain = a true block; the ring reveals the wait shape (futex/epoll/read). Minimal bloat, keyed behind the existing trace gate.

- **Sentinel:** Protect bootability and the smaller-binary traces. The change must be mode-additive: node/busybox keep their full trace (mode 1) byte-for-byte; only the >=64MB claude path switches to heartbeat (mode 2). No CR3/paging change, so boot_smoke and every regression stay green. lxtr's full-print path must guard strictly on mode==1 so the heartbeat mode never re-enables the 21MB spew.

- **Scholar:** The signal we need is *diversity over time*. A genuinely-initializing Bun issues varied syscalls (mmap/openat/read/futex/epoll_pwait churn). A deadlock collapses to a tiny repeating set (e.g. all 202 futex, or epoll_pwait with no fd ready). The 32-entry ring captured at each heartbeat is exactly the window to read that off. Pair the count (progress) with the ring (shape) and the verdict is unambiguous.

- **Engineer:** Implement as a 3-state trace: 0=off, 1=full per-syscall, 2=heartbeat. Static ring `g_lx_sring[32]` + `g_lx_srp` + `g_lx_scount`; record on every dispatch; emit `[HB <count> L:<csv>]` every 50000. efi_main passes mode 2 for has_interp && size>=64MB, mode 1 for has_interp && <64MB, else 0. Then run claude with a capped drain and read the tail.

- **Pathfinder:** Whatever the verdict, ship it. If progressing → bump the drain (give Bun's finite `--version` path the wall-clock) and report how far it got. If blocked → the ring names the missing piece (a futex op, eventfd, an epoll detail) and we fix that rung. Either outcome is a verified step toward "native Claude Code talks on Amni-Core." Bundle the diagnostic + the next concrete move.

**Verdict (unanimous):** Add the heartbeat trace mode (mode 2), route claude to it, run with a capped drain, and read progress-vs-block off the count+ring. Act on the verdict in the same iteration. No paging/boot change → regressions stay green.
