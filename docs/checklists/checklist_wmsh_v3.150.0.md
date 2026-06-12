# Checklist — v3.150.0: the real busybox shell runs a script in a window

- [x] Scan: v3.149 ran ls; go bigger -> the REAL busybox sh interpreting a script (loop + var expansion) rendered in a console; reuse wmls exec+pipe+console path; no kernel change
- [x] Guardian council (docs/guardian_councils/guardian_council_wmsh_v3.150.md) — unanimous, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.149)
- [x] wmsh.c (cow2: present 160x120 console; pipe; fork; child dup2(pf[1],1)+execve("/bin/busybox",{busybox,sh,-c,"echo START17; for i in a b c; do echo row-$i; done; echo end99"}); parent wait4 + read 512 + AMNI_WM_WRITE; rows = white-glyph bands; hasend = bytes contain "end99"; ok = id>=0 + reaped + n>0 + rows>=4 + hasend; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qwmsh.ps1 (serial, port 55796) + qwmsh_shot.ps1 (screendump, ports 55798/55800)
- [x] Build clean: build_all.sh (staged wmsh) + fetch_node.sh
- [x] DEBUGGED: first attempt fed the script via a STDIN pipe -> busybox ash blocked on stdin (expects EOF/TTY) -> n=0 no output. FIX: switched to `sh -c "<script>"` (script as argv, no stdin dependency) -> works.
- [x] VERIFIED `linux cow2:/wmsh`: busybox sh -c ran the for-loop script -> 5 lines (START17/row-a/row-b/row-c/end99) rendered -> `wmsh-17 busybox-sh-ran-script-in-window n=032 rows=5 end=1` + exit 0 (n=32 bytes matches the output, end99 substring present)
- [x] SCREENSHOT delivered: the shell's script output in a console window
- [x] NO regression (pure userspace): qwmls wmls-17, qwmexec wm-exec-17, qforkcow3exec, qwmansi wm-ansi-17, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.149.0 -> 3.150.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = script via -c argv, not typed live; stdin-pipe path made ash block) + pushed origin/master
- [x] memory file updated
