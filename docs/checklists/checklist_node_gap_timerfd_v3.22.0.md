# Checklist — v3.22.0 Node-startup gap-probe + timerfd (rung 3 scoping + rung 4)

- [x] Guardian council (5/5) + backups *.v3.22.0.bak (exec.h, efi_syscalls.c, linuxabi.c, build.sh, build_all.sh)
- [x] exec.h: amni_kernel_api_t += sys_timerfd_create, sys_timerfd_settime
- [x] efi_syscalls.c: FK_TIMERFD; efi_sys_timerfd_create/settime (evcount=expiry-ns, size=interval-ns, rdtsc clock); efi_fd_readable FK_TIMERFD (rdtsc>=expiry); efi_sys_read FK_TIMERFD (expirations u64, one-shot clear / interval rearm); api hooks
- [x] linuxabi.c: case 283 timerfd_create, 286 timerfd_settime -> hooks; 289 signalfd4 -> eventfd placeholder (never fires, honest); 157 prctl -> 0
- [x] programs/linuxgap.c (raw-syscall): probe clock_gettime(MONO/REAL), getrandom, eventfd2, epoll_create1, pipe2, timerfd_create/settime, signalfd4, prctl, set_robust_list, rt_sigprocmask, futex(WAKE), madvise, mmap big-arena -> print ret + OK/MISSING; THEN timerfd+epoll demo (arm ~10ms, epoll_wait until EPOLLIN, read expirations) + summary
- [x] programs/build.sh + scripts/build_all.sh staging for linuxgap
- [x] scripts/qgap.ps1 (qjit-style serial runner, no net: linux linuxgap)
- [x] static-musl Node: probe obtainability; if not cleanly static, say so + scope V8 build in node_plan rung 3 (NO multi-hour build in loop)
- [x] build_all (clean, kernel size noted; linuxgap built+staged)
- [x] run_tests (>=5399 + host tests PASS, incl test_linuxabi)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (qgap.ps1): which syscalls OK/MISSING; timerfd FIRED via epoll (expirations=1) — report HONESTLY
- [x] docs/node_plan.md rung 3 + rung 4 status
- [x] changelog + arch-map + memory + version bump 3.22.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
