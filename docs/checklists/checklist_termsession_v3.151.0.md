# Checklist — v3.151.0: a terminal session (multiple shell commands, one scrolling console)

- [x] Scan: v3.150 ran one shell script; make it a SESSION (several commands, each $ cmd prompt + output, scrolling into one console = transcript); reuse wmsh path per command + the console scroll ring; no kernel change
- [x] Guardian council (docs/guardian_councils/guardian_council_termsession_v3.151.md) — unanimous, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.150)
- [x] termsession.c (cow2: present 160x120 console; runcmd(cmd) = AMNI_WM_WRITE "$ "+cmd+"\n" + pipe + fork + child dup2(pf[1],1)+execve("/bin/busybox",{busybox,sh,-c,cmd}) + parent wait4 + read 256 + AMNI_WM_WRITE output; run C1="echo hello-amni", C2="echo $((6 + 11))", C3="echo bye-zz77"; ok = id>=0 + rows>=5 + last output contains "zz77") + build.sh recipe + build_all.sh staging
- [x] qtermsession.ps1 (serial, port 55802) + qtermsession_shot.ps1 (screendump, ports 55804/55806)
- [x] Build clean: build_all.sh (staged termsession) + fetch_node.sh
- [x] VERIFIED `linux cow2:/termsession`: 3 sh commands ran in sequence (cr3 pid2/3/4), each prompt+output rendered into one scrolling console (6 lines), arithmetic $((6+11))=17 -> `termsession-17 three-shell-commands-transcript rows=6 last=1` + exit 0 ("zz77" in the last output)
- [x] SCREENSHOT delivered: the terminal transcript ($ echo hello-amni / hello-amni / $ echo $((6+11)) / 17 / $ echo bye-zz77 / bye-zz77)
- [x] NO regression (pure userspace): qwmsh wmsh-17, qwmls wmls-17, qforkcow3exec, qwmterm wm-term-17, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.150.0 -> 3.151.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = commands are a fixed scripted sequence, not typed live) + pushed origin/master
- [x] memory file updated
