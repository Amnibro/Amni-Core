# Checklist — v3.149.0: busybox `ls --color` rendered live in a console window

- [x] Scan: 2D desktop mechanics done; run a REAL tool -> busybox ls reading the FS; reuse wmexec/wmansi data path (exec + pipe + ANSI console); no kernel change
- [x] Guardian council (docs/guardian_councils/guardian_council_wmls_v3.149.md) — unanimous, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.148)
- [x] Checked getdents support: syscall 217 -> sys_read on the dir fd; verified ls actually enumerates the root (real listing, not stub)
- [x] wmls.c (cow2: present 160x120 console; pipe; fork; child dup2(pf[1],1)+execve("/bin/busybox",{busybox,ls,--color=always,/}); parent wait4 + read up to 512 bytes + AMNI_WM_WRITE; rows = bands with non-bg glyph pixels [listing is multi-colored, not just white]; ok = id>=0 + pipe + reaped + n>0 + rows>=2; marker via fd 2 since cow2 shares the fd table) + build.sh recipe + build_all.sh staging
- [x] qwmls.ps1 (serial, port 55790) + qwmls_shot.ps1 (screendump, ports 55792/55794)
- [x] Build clean: build_all.sh (staged wmls) + fetch_node.sh
- [x] VERIFIED `linux cow2:/wmls`: busybox ls --color=always / fork+exec'd, enumerated the real root, 512 bytes piped + rendered -> `wmls-17 busybox-ls-in-console n=512 rows=6` + exit 0
- [x] SCREENSHOT delivered: the real colored directory listing in a console window
- [x] NO regression (pure userspace): qwmexec wm-exec-17, qwmansi wm-ansi-17, qforkcow3exec, qdeskdrag deskdrag-17, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.148.0 -> 3.149.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = pipe read takes the first 512-byte chunk of the listing) + pushed origin/master
- [x] memory file updated
