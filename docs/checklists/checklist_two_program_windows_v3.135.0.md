# Checklist — v3.135.0: a multi-process desktop (two program windows)

- [x] Scan: wmexec (one real-program console), AMNI_WM_MOVE (0x41570004), two-cow2-forks bound (g_lx_cow2_n<2)
- [x] Guardian council (docs/guardian_councils/guardian_council_two_program_windows_v3.135.md)
- [x] wmtwo.c (present 2 consoles; AMNI_WM_MOVE B to (40,150); runinto(idA, busybox seq 1 3) + runinto(idB, busybox seq 4 6) = pipe+fork+child[dup2(pf[1],1)+execve]+parent[wait4+read+AMNI_WM_WRITE]; bandrows per window; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qwmtwo.ps1 (serial cow2:/wmtwo, port 55716) + qwmtwo_shot.ps1 (screendump, ports 55717/55718)
- [x] VERIFIED `linux cow2:/wmtwo`: wmtwo-17 two-program-windows rA=3 rB=3 + exit 0 (window A = busybox seq 1 3 -> 1,2,3; window B = busybox seq 4 6 -> 4,5,6; two sequential cow2 fork+exec)
- [x] SCREENSHOT delivered: two console windows -- top shows 1/2/3, bottom shows 4/5/6 (two real programs' outputs)
- [x] NO kernel change (userspace test + build/staging only) -> kernel byte-identical to v3.134 (git confirms no src/kernel diff)
- [x] NO regression (single-probes): boot PASS; wmexec-17, wmstream-17 (re-run; 1st grep miss), forkcow3b two-concurrent-children, wmclose-17
- [x] full qreg ALL-REG-PASS (True, clean 1132B solo run) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.134.0 -> 3.135.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (two-program-windows multi-process desktop)
