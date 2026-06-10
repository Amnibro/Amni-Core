# Checklist — v3.71.0: AF_UNIX socketpair (rung 2 start) 🎉

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.71.md)
- [x] Found wall: fork+exec of same-vaddr program needs SEPARATE address spaces → CR3-fork scoped (honest pivot)
- [x] Backups → backups/{linuxabi.c,efi_syscalls.c}.v3.71.0.bak
- [x] FK_UNIX fd kind (write-pipe=pipe_idx, read-pipe=evcount)
- [x] efi_sys_socketpair: 2 pipe slots + 2 fds cross-wired + api->sys_socketpair (exec.h decl)
- [x] read/write/readable/writable/close: FK_UNIX branches (additive; existing kinds untouched)
- [x] linuxabi case 53 (socketpair)
- [x] programs/sockpairtest.c (ping sv[0]→sv[1], pong sv[1]→sv[0] → sockpair-ok-17) + build.sh + build_all staging
- [x] VERIFIED standalone: sockpair-ok-17, exit 0, ENOSYS none
- [x] Added sockpairtest to qreg
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (final confirm pending), qrg recursive (unaffected)
- [x] Scoped COW/CR3 fork (general fork + fork-then-exec) + named AF_UNIX (bind/listen/accept/connect) in node_plan
- [x] changelog + node_plan + arch-map + version 3.71
- [ ] commit + push origin master
- [ ] ScheduleWakeup v3.72
