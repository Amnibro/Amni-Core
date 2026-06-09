# Guardian Council — Amni-Layer/Linux: REAL pthreads via deferred clone (v2.73.0)

**Question:** Make real pthreads work (the prior cooperative-inside-clone deadlocked on __tl_lock).

- **Architect:** DEFERRED model. clone records a PENDING thread {child_stack, fn, tls, ctid, ret_rip,
  flags, tid} and returns the tid immediately — the parent continues and RELEASES __tl_lock. The child
  runs LATER, at pthread_join's FUTEX_WAIT (lock free now). Vote: deferred.
- **Engineer:** Launch the deferred child from futex_wait: save parent entry-state + FS, amni_setjmp,
  set FS=tls, jmp the CLONE's ret_rip on child_stack with rax=0/r9=fn/rbp=0. Child runs fn ->
  __pthread_exit (tl_lock now succeeds) -> SYS_exit -> intercept as THREAD-exit (clear *ctid=0,
  longjmp back to the futex call site) -> futex returns 0, parent rechecks + join completes.
- **Scholar:** KEY discovery during bring-up: modern musl join waits on `t->detach_state`, NOT
  `t->tid`/ctid. So match the deferred run on ANY FUTEX_WAIT while a thread is pending (a wait = blocked
  until another thread acts = our deferred child), not on uaddr==ctid. mprotect(10)/madvise(28)->0 to
  smooth musl's guard-page setup.
- **Sentinel:** Single-CPU cooperative-deferred (honest: not preemptive). Pending table bounded (8).
  boot_smoke green. The child shares the address space (CLONE_VM, no CR3 switch) so g_val is visible.
- **Pathfinder:** This opens Node's thread pool (libuv). VERIFY muslthread: rc=0 + join + g_val=153.

## Decision — UNANIMOUS
Deferred clone (record + return tid) + run-at-futex-wait + thread-exit interception; match on any
FUTEX_WAIT with a pending thread; mprotect/madvise stubs. Verified `linux muslthread` -> pthread_create
rc=0, joined g_val=153, exit 0. Creed: v2.73.0 (no 6), septidecimal, light over evil.
