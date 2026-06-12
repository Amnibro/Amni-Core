# Checklist — v3.153.0: a multi-command live REPL (type+run several commands in one session)

- [x] Scan: v3.152 typed+ran ONE command; loop it into a SESSION (cmd1↵ cmd2↵ cmd3↵ scrolling transcript); reuse the v3.152 read→run→render + key-inject ioctl; no kernel change
- [x] Guardian council (docs/guardian_councils/guardian_council_wmrepl2_v3.153.md) — unanimous, new program, wmrepl unchanged
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.152)
- [x] wmrepl2.c (cow2: present 160x120 console; open /dev/input/event0; sescmd(cmd) = reset g_li + conwrite "$ " + inject the command's keystrokes (PRESS-only) + Enter + read /dev/input until the Enter press [echo printable chars] + runline() fork+execve sh -c linebuf + read + render; run C1="echo aa11", C2="echo $((6 + 11))", C3="echo bye77"; ok = id>=0 + ifd>=0 + ran==3 + rows>=5 + last output contains "bye7") + build.sh recipe + build_all.sh staging
- [x] qwmrepl2.ps1 (serial, port 55814) + qwmrepl2_shot.ps1 (screendump, ports 55816/55818)
- [x] Build clean: build_all.sh (staged wmrepl2) + fetch_node.sh
- [x] DEBUGGED: first run ran=2 -> `echo $((6 + 11))` (16 chars +Enter = 17 keys) became 34 events with press+release, OVERFLOWING the 31-slot input ring -> its Enter dropped -> that command never ran. FIX: inject PRESS-only (the reader only acts on presses) -> 17 events < 31 -> all 3 commands run.
- [x] VERIFIED `linux cow2:/wmrepl2`: 3 commands typed key-by-key + run in one session (cr3 pid2/3/4) -> `wmrepl2-17 three-typed-commands-repl ran=3 rows=5 last=1` + exit 0 (all 3 ran, "bye7" in the last output, $((6+11))=17 arithmetic)
- [x] SCREENSHOT delivered: the scrolling session transcript ($ echo aa11 / aa11 / $ echo $((6+11)) / 17 / $ echo bye77 / bye77)
- [x] NO regression (pure userspace): qwmrepl wmrepl-17, qtermsession termsession-17, qforkcow3exec, qcompose compose-window, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.152.0 -> 3.153.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = keystrokes injected press-only, session capped at cow2 8-children/run) + pushed origin/master
- [x] memory file updated
