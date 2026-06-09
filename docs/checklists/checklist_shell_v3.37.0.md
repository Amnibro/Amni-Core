# Checklist — v3.37.0 stock shell runs scripts

- [x] Backups → `backups/{linuxabi,efi_main}.c.v3.37.0.bak`
- [x] Probe `busybox sh -c` → surfaced ENOSYS 110 (getppid) + argv quote-splitting bug
- [x] Implement process-id/job-control syscalls: 110 getppid→0, 109 setpgid→0, 111 getpgrp / 112 setsid / 121 getpgid / 124 getsid → 1 (shared with 39 getpid)
- [x] Quote-aware argv in `linux` command (efi_main.c): honor single + double quotes (strip + join within token)
- [x] `bash scripts/build_all.sh` + `bash scripts/fetch_node.sh`
- [x] VERIFY: `qbusybox -Cmd "/bin/busybox sh -c 'echo …; pwd; uname'"` → echo + pwd work, ENOSYS none; `for i in a b c; do echo …; done` → 3 iterations + exit 0
- [x] `bash scripts/run_tests.sh` → 5399 passed, 0 failed
- [x] `boot_smoke.ps1` PASS (autorun 4/4)
- [x] No regression: node --version (v22.22.2), busybox ls + echo, dynhello+muslthread, qpoll (EPOLLIN both sockets 1292B)
- [x] changelog + node_plan + arch-map + memory + USB refresh + commit/push
- Scoped next (v3.38.0): fork+execve (external commands — multi-process model) → full shell power; + the no-fd ref'd-handle Node loop (libuv reproducer)
