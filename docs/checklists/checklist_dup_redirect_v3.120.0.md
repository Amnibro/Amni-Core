# Checklist — v3.120.0: dup2 stdout/stderr->pipe redirect (real) + node-context fork-isolation diagnostic

- [x] Scan amni_linux_exec + efi_sys_write + case 60 vfork restore + amni_linux_proc_reset
- [x] FOUND gap 1: efi_sys_write gated on fd>=3 -> a dup2'd fd 1 (stdout) ignored -> writes to console not the pipe
- [x] FOUND gap 2: amni_linux_exec clears g_lx_vfork_pending + proc_reset on entry -> vfork-child exec loses node's parent-restore
- [x] Guardian council (docs/guardian_councils/guardian_council_dup_redirect_v3.120.md)
- [x] Back up revert targets (backups/{linuxabi.c,efi_syscalls.c}.v3.120.bak)
- [x] ATTEMPTED full fix: efi_sys_write fd>=1 + gate exec-reset on !vfork_pending + fd-table snapshot/restore across the vfork child
- [x] RESULT: (b)gate+(c)snapshot CRASHED ("Can't find image information"+fault) -- busybox in node's SHARED space + node's clone-threads still in g_lx_pend faults on restore -> node-context fork needs REAL isolation (not vfork-share)
- [x] REVERTED the crash-causing parts (exec-reset gate + fd snapshot/restore) to v3.119 backups (bootability protected)
- [x] KEPT only the safe correct part: efi_sys_write fd>=3 -> fd>=1 (honor a dup2'd fd 1/2)
- [x] dupwrite.c (pipe + dup2(pw,1) + write(1,"dupwrite-17") + read(pr) + verify captured) + build.sh recipe + build_all.sh staging + qdupwrite.ps1
- [x] VERIFIED `linux /dupwrite`: dupwrite-ok-17 stdout-redirected-to-pipe + exit 0 (write to dup2'd fd 1 landed in the pipe, NOT console; read captured it)
- [x] NOTE: this correctly moves node's spawn output into node's pipe (off console) -> v3.119 "amni-spawn-42 on console" side-effect gone (it only happened because the redirect was broken); node still doesn't resume (the fork-isolation gap) -> qspawn is now a diagnostic, not a pass marker
- [x] NO regression: node True/True (normal stdout fine), forkexec4 True, claude --version 2.1.112, boot_smoke PASS
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.119.0 -> 3.120.0
- [x] commit (NO coauthor trailer) + push origin/master (linuxabi.c fully reverted; efi_syscalls.c = only the write fd>=1 fix)
