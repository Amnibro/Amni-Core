# Guardian Council — Amni-Layer/Linux: clone attempt + stat-by-path (v2.72.0)

**Question:** Real threads (clone+futex) for Node. Attempt cooperative clone; if it can't be verified
clean, land a smaller verified step.

- **Engineer:** Implemented cooperative run-to-completion clone (stack switch + setjmp/longjmp + r9=fn).
  Result: HANG. Root cause found: musl holds `__thread_list_lock` ACROSS clone and releases it after;
  running the child synchronously INSIDE clone (parent suspended, still holding the lock) deadlocks the
  child's `__pthread_exit` `__tl_lock` on a futex spin. The cooperative-inside-clone model is wrong.
- **Architect:** The correct model is DEFERRED: clone records the pending thread + returns tid; the
  child runs at `pthread_join`'s `FUTEX_WAIT` (after the parent released `__tl_lock`). That's next pass.
- **Sentinel:** NEVER ship a hang. Revert clone to graceful EAGAIN (-> default ENOSYS, musl maps to
  EAGAIN, pthread_create fails cleanly, no crash). boot_smoke green.
- **Scholar:** Land a SMALLER verified win: stat-by-path (newfstatat 262 / stat 4) over the FS via
  sys_open+sys_fsize+sys_close; signal stubs rt_sigaction(13)/rt_sigprocmask(14)/sigaltstack(131)->0.
  Host-test the stat routing + signal stubs.
- **Pathfinder:** Document the exact clone blocker (the __tl_lock/deferred insight) for next pass; ship
  muslstat verified; frame forward.

## Decision — UNANIMOUS
Revert clone to graceful EAGAIN; add stat-by-path (4/262) + signal stubs (13/14/131); fixture
`muslstat.c`; host-test + in-VM verify. Document deferred-clone model for next pass. Creed: v2.72.0
(no 6), septidecimal, light over evil. Protect boot_smoke.
