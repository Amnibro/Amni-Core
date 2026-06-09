# Checklist — v3.32.0 STOCK NODE RUNS (node --version -> v22.22.2)

- [x] Guardian council (5/5) + backup efi_syscalls.c.v3.32.0.bak
- [x] Root cause of PlatformInit (s.flags)!=(-1): trace showed fcntl(72) before the assert; Node checks fcntl(fd,F_GETFL) on stdio fds 0/1/2; efi_sys_fcntl returned -9(EBADF) for fd<3 -> musl -1 -> CHECK_NE(flags,-1) fails
- [x] FIX: efi_sys_fcntl F_GETFL(3) returns valid flags (O_RDWR=2, |O_NONBLOCK for nonblock sockets) for ANY fd incl 0/1/2; F_SETFL(4) nonblock path preserved
- [x] build_all + fetch_node + qnode: `linux /usr/bin/node --version` -> **v22.22.2** printed, exit 0, ENOSYS none, NO fault
- [x] run_tests 5399/0 incl test_linuxabi; boot_smoke PASS
- [x] Regression: busybox (qbusybox) + dynhello (qdyn) run; qpoll TCP nonblock/epoll still works (F_SETFL preserved)
- [x] docs/node_plan.md: NODE RUNS milestone + next (exercise more of Node toward Claude Code)
- [x] changelog + arch-map + memory + version bump 3.32.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
