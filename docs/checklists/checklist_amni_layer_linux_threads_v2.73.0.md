# Checklist — Amni-Layer/Linux: REAL pthreads via deferred clone (MILESTONE) v2.73.0

- [x] Guardian council + backups (*.v2.73.0.bak)
- [x] linuxabi.c: pending-thread table g_lx_pend[8]; amni_linux_clone_record (clone records pending +
      sets *ctid/*ptid=tid + returns tid immediately, parent releases __tl_lock)
- [x] linuxabi.c: amni_linux_futex_wait (on FUTEX_WAIT with a pending thread: save parent state+FS,
      amni_setjmp, set FS=tls, jmp clone ret_rip on child_stack rax=0/r9=fn/rbp=0; on return restore
      parent state+FS, futex returns 0)
- [x] linuxabi.c syscall0: intercept clone(56)->record, futex(202) FUTEX_WAIT->run pending,
      exit(60/231) in clone-child -> clear *ctid=0 + longjmp back to the futex call site (thread-exit
      not process-exit)
- [x] KEY FIX: match the deferred run on ANY FUTEX_WAIT with a pending thread (modern musl join waits on
      t->detach_state, NOT ctid) -- first match-by-ctid hung, first-pending works
- [x] dispatch: mprotect(10)/madvise(28)->0 (musl guard-page setup)
- [x] host-verify test_linuxabi (34/34, compiles with clone/futex code)
- [x] build_all OK (BOOTX64.EFI 571392 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE (MILESTONE): `linux muslthread` -> pthread_create rc=0, joined g_val=153 (worker
      thread RAN + set shared g_val via CLONE_VM), done, exit 0 (build/muslthread.png)
- [x] changelog + architecture-map + memory; engineering build v2.73.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + muslthread)
- [ ] NEXT: multi-thread fixture (2-3 workers) + detached threads (__unmapself path) -> toward Node's
      libuv thread pool; then epoll/eventfd for Node's event loop
