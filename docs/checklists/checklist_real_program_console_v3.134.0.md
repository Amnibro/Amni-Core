# Checklist — v3.134.0: a real program's stdout in a console window

- [x] Scan: forkexec (cow2 fork+execve), dupwrite (dup2 stdout->pipe), wmstream (pipe->console), efi_sys_write (fd 2 -> console at line 166)
- [x] Guardian council (docs/guardian_councils/guardian_council_real_program_console_v3.134.md)
- [x] wmexec.c (cow2: present a console; pipe; fork; child dup2(pf[1],1) + execve("/bin/busybox",{busybox,seq,1,6}); parent wait4 + read(pf[0]) + AMNI_WM_WRITE + bandcount rows; marker via fd 2 since the cow2 fd table is shared) + build.sh recipe + build_all.sh staging
- [x] qwmexec.ps1 (serial cow2:/wmexec, port 55712) + qwmexec_shot.ps1 (screendump, ports 55713/55714)
- [x] VERIFIED `linux cow2:/wmexec`: wmexec-17 real-program-output-in-console n=12 rows=6 + exit 0 (busybox seq 1 6 -> "1\n..6\n" = 12 bytes -> 6 console rows)
- [x] SCREENSHOT delivered: a console window showing busybox's real output 1,2,3,4,5,6 + cursor
- [x] NO kernel change (userspace test + build/staging only) -> kernel byte-identical to v3.133 (git confirms no src/kernel diff)
- [x] NO regression (single-probes): boot PASS; wmstream-17, wmterm-17, forkexec4 busybox launched True, wmyield-17
- [x] full qreg ALL-REG-PASS (True, clean 1132B solo run) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.133.0 -> 3.134.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (real-program-output console + the shared-fd-table fd2-marker note)
