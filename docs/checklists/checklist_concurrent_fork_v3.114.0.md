# Checklist — v3.114.0: concurrent fork+EXEC (shell->app-launch primitive)

- [x] Scan: v3.113 multi-child concurrent fork; identify the exec blocker (case 59 `if(g_lx_clone_cur)return -13`)
- [x] Study the serial cow: exec machinery (lx_execve_cb + cow_exec_alloc + amni_linux_cow_exec_jump; already runs under a child CR3 -- forkexec proven)
- [x] Guardian council (docs/guardian_councils/guardian_council_concurrent_fork_v3.114.md)
- [x] Back up revert targets (backups/{linuxabi.c,efi_main.c}.v3.114.bak)
- [x] linuxabi.c: pend +fk_progphys (stored in case 57 = pcp); amni_linux_cow2_exec_phys() accessor + linuxabi.h decl
- [x] linuxabi.c case 59: relax the exec gate -> allow a forkstyle child (clone THREAD still -13)
- [x] efi_main.c lx_execve_cb: cow2phys=amni_linux_cow2_exec_phys(); cowx |= cow2phys; cowphys=cow2phys?:cow_child_phys; g_cow_exec_phys=cowphys
- [x] forkcow3exec.c (parent forks; child execve /exectest; parent g_pg+=100 + wait4) + build.sh recipe + build_all.sh staging + qforkcow3exec.ps1
- [x] Build clean; forkcow3exec staged
- [x] VERIFIED `linux cow2:/forkcow3exec`: exec-win-17 (child exec'd a DIFFERENT program) + forkcow3exec-17 child-exec+parent-concurrent (parent reaped status 0, g_pg=1100 isolated) + exit 0
- [x] Probe gotcha (honest): first RESULT False = PowerShell -match treated the literal `+` in the marker as regex; OS output was correct; fixed probe to literal match forkcow3exec-17 AND exec-win-17
- [x] NO regression: serial forkexec4 (busybox exec) True/True; 2-child concurrent fork True; node True/True; claude --version 2.1.112; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.113.0 -> 3.114.0
- [x] commit (NO coauthor trailer) + push origin/master
- NOTE: the exec'd child here runs+exits quickly (no mid-exec yield); a longer-lived exec'd child interleaving with the parent = a follow-up rung
