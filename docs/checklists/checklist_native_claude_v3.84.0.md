# Checklist — v3.84.0: LIVE fork(57) wiring — the real syscall path drives the g_lx_proc table (vfork returns unchanged)

- [x] Guardian council (council folded into changelog/node_plan; observational-slice plan)
- [x] Backups → backups/{linuxabi.c,test_linuxabi.c,efi_main.c}.v3.84.0.bak
- [x] linuxabi.c: fork(57/58) mints child pid via amni_linux_proc_alloc(1,...) (shared pid, child still 2); exit(60) vfork path -> amni_linux_proc_set_zombie(child,status); wait4(61) -> amni_linux_proc_reap(1,0); proc_reset at both per-run reset sites; RETURN VALUES unchanged (observational)
- [x] tests/test_linuxabi.c: drive REAL dispatch (57->0 count1, 60(9)->child+zombie, 61->child+status+reap+count0)
- [x] efi_main.c gated `lxproc` cmd (dispatch 57/60/61 + count transitions + lxproc-ok-17); qlxproc.ps1 runner; added to qreg
- [x] VERIFY: host test PASS + lxproc-ok-17 (fork->count1, exit9->childpid2, wait4->reap2 status9 count0)
- [x] SAFETY: side-effects on the unchanged vfork flow; no CR3/dup_into/scheduler/boot change; forktest green
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (3rd run clean; earlier blips = serial-timing flakiness), qrg recursive (in qreg)
- [x] HONEST: table populated+reaped by the live syscall path; fork does NOT yet copy the address space / run a child CR3; gated real-COW-fork next
- [x] changelog + node_plan + arch-map + version 3.84
- [x] commit + push + ScheduleWakeup ≈90s
