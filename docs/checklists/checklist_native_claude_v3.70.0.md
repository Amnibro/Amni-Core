# Checklist — v3.70.0: multiprocess rung 1 — fork (vfork-class) + wait4 🎉

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.70.md)
- [x] Studied cooperative model (clone_record + lx_run_one jump + exit longjmp)
- [x] Backups → backups/linuxabi.c.v3.70.0.bak
- [x] Globals: g_lx_pidctr + vfork_pending + vf_rip/rsp/flg/cpid + zombie {zpid,zstatus,zreaped}
- [x] fork(57)+vfork(58): record parent rip/rsp/flags+cpid, set vfork_pending, return 0 (child runs)
- [x] exit(60/231): if vfork_pending → record zombie status + restore parent ctx + return cpid (child's _exit transforms into parent's fork-return via normal epilogue); else normal exit. SAFE: non-forkers untouched
- [x] wait4(61)+247: return zombie pid + write status<<8 (WEXITSTATUS); ECHILD if none
- [x] vfork/zombie/pid state reset per linux run (run + exec)
- [x] programs/forktest.c + build.sh + build_all staging
- [x] VERIFIED standalone: forktest-child-17 + forktest-parent-17, exit 0, ENOSYS none
- [x] Added forktest to qreg
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (final confirm pending), qrg recursive=True (unaffected)
- [x] Scoped rung 1.5 (COW fork via per-process CR3 + fork-then-exec) in node_plan
- [x] changelog + node_plan + arch-map + version 3.70
- [ ] commit + push origin master
- [ ] ScheduleWakeup v3.71 (rung 1.5: fork-then-exec + COW, then AF_UNIX)
