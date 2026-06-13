# Guardian Council — Real Threading (futex correctness), v3.192.0

**Question:** How do we make `pthread_create`/mutex/condvar/join actually work for real Linux binaries (musl/glibc) on Amni-Core, retiring the "threading deadlocks" gate — the prerequisite for Xvfb, browsers, Electron, Steam?

**Diagnosis (verified by reading src/kernel/linuxabi.c + ksubstrate.c):** Two scheduler worlds. (1) A real *preemptive* timer scheduler already exists in the substrate (`amni_sub_start_preempt`, PIT IRQ0). (2) Linux binaries run on a *cooperative green-thread* scheduler (`g_lx_pend[]`, setjmp/longjmp). The cooperative one has no futex value/queue semantics: `FUTEX_WAIT` never checks `*uaddr==val` and `FUTEX_WAKE` is a no-op. musl's thread `start()` does `__wait(&control)` (a futex WAIT) to sync with the parent; the parent sets `control` + WAKEs before the cooperative child first runs, so the child must see `*uaddr != val` and return EAGAIN. The missing value-check is the deadlock.

## Guardians

- **Architect:** Keep the cooperative green-thread model (it already coexists with cow2 multiprocess and node's libuv parking). Add *correct* futex: value-check on WAIT, a uaddr-keyed wait/wake on the existing `g_lx_pend` slots, and teach `lx_run_one` about a `blocked` flag. Smallest change that closes the real gap. **Phase 1.**
- **Sentinel:** PROTECT-BOOTABILITY. The change is confined to the futex path + the scheduler pick condition; node/cow2/boot must stay green (node parks on epoll, not futex-wait, so it's unaffected; cow2 forkstyle threads don't set `fblocked`). Verify boot_smoke + a node run after the change, not just the thread test.
- **Scholar:** musl is simpler than glibc (no requeue in the cond path) — prove on musl first (`muslthread` = 1 thread+join, `muslthreads` = 3 threads+mutex). The value-check is sufficient for the startup handshake; WAKE-by-uaddr covers contended mutex/cond. Timed waits fall back to a bounded cooperative yield so they can never hard-hang.
- **Engineer:** Implement `lx_futex(uaddr,op,val,to)`: WAKE → clear `fblocked` on up to `val` slots matching `fuaddr`; WAIT → `*uaddr!=val`→EAGAIN, else clone-thread sets `fblocked`+`fuaddr` and `lx_park()`s (resumed only when a WAKE clears it); top-level main thread drives `lx_run_one` until the word changes. No new globals beyond two struct fields.
- **Pathfinder:** Phase 1 (correct cooperative futex) unblocks the huge class of well-behaved pthread apps — exactly what Xvfb/toolkits use at startup. Phase 2 (adapt the proven substrate PIT ISR to preempt green-threads) is a *separate, later* rung for spin-heavy/truly-parallel apps. Don't couple them.

## Verdict (majority)
Phase 1 — correct cooperative futex — now. Confined, verifiable on real musl pthread binaries, preserves bootability. Preemption is a later, independent rung.
