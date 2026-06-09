# Checklist — Amni-Layer/Linux: clone investigation + stat-by-path v2.72.0

- [x] Guardian council + backups (*.v2.72.0.bak)
- [x] CLONE ATTEMPT (cooperative run-to-completion): implemented stack-switch + setjmp/longjmp + r9=fn
      thread launch. RESULT: HANG. Root cause FOUND: musl holds __thread_list_lock across clone; running
      the child synchronously inside clone (parent suspended holding the lock) deadlocks the child's
      __pthread_exit -> __tl_lock futex spin. -> The correct model is DEFERRED (run the child at
      pthread_join's FUTEX_WAIT, after the parent released __tl_lock). DOCUMENTED for next pass.
- [x] REVERTED clone to graceful: falls to default ENOSYS -> musl maps to EAGAIN; muslthread prints
      pthread_create rc=11 + exits 0 cleanly (NO hang) -- verified in-VM
- [x] linuxabi.c dispatch: stat-by-path newfstatat(262) (handles AT_EMPTY_PATH fd-stat + path-stat via
      sys_open/sys_fsize/sys_close) + legacy stat(4); signal stubs rt_sigaction(13)/rt_sigprocmask(14)/
      sigaltstack(131) -> 0
- [x] programs/muslstat.c (real libc stat() by path); build.sh + build_all.sh build/stage via zig
- [x] test_linuxabi.c: newfstatat(path)->S_IFREG+size, stat(path)->S_IFREG, signal stubs -- now 34/34
- [x] host-verify test_linuxabi (34/34)
- [x] build_all OK (BOOTX64.EFI 569856 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux muslstat hello.txt` -> size=257 bytes, regular file, exit 0 (build/muslstat.png);
      `linux muslthread` -> pthread_create rc=11 graceful, exit 0
- [x] changelog + architecture-map; engineering build v2.72.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + all fixtures + muslstat)
- [ ] NEXT: DEFERRED clone model -> clone records pending thread + returns tid; run child at
      pthread_join's FUTEX_WAIT (parent has released __tl_lock) -> real pthreads -> Node thread pool
