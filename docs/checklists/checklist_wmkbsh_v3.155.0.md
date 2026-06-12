# Checklist — v3.155.0: a real-keyboard terminal (type on a physical keyboard, run commands)

- [x] Scan: v3.154 delivers real PS/2 scancodes to /dev/input; v3.153 runs a typed REPL on injected ASCII; compose = set-1 scancode->ASCII map + the REPL; no kernel change
- [x] Guardian council (docs/guardian_councils/guardian_council_wmkbsh_v3.155.md) — unanimous, userspace map, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.154)
- [x] wmkbsh.c (cow2: static KMAP[64] set-1 scancode->ASCII [a=0x1E e=0x12 c=0x2E h=0x23 o=0x18 spc=0x39 z=0x2C q=0x10 4=0x05 2=0x03 enter=0x1C->'\n' ...]; present 160x120 console; open /dev/input; drain synthetic open-event; conwrite "$ "; busy-read /dev/input -> for each EV_KEY press map scancode->char; on '\n' run lbuf via fork+execve sh -c + render, else append+echo; ok = id>=0 + ifd>=0 + done + gl>=7 + output contains "zq42") + build.sh recipe + build_all.sh staging
- [x] qwmkbsh.ps1 (serial 55828 + monitor 55830: launch `linux cow2:/wmkbsh`, send `sendkey e c h o spc z q 4 2 ret` via the monitor while it polls) + qwmkbsh_shot.ps1 (55832/55834 + screendump)
- [x] Build clean: build_all.sh (staged wmkbsh) + fetch_node.sh
- [x] VERIFIED `linux cow2:/wmkbsh` + QEMU sendkey: typed "echo zq42" on the real keyboard -> mapped, echoed, Enter ran it via sh -> `wmkbsh-17 real-keyboard-typed-and-ran-command gl=09 out=1 done=1` + exit 0 (9-char line accumulated, "zq42" in the output)
- [x] SCREENSHOT delivered: the typed "$ echo zq42" command + its "zq42" output in the console
- [x] NO regression (pure userspace): qwmkey wmkey-17, qwmrepl2 wmrepl2-17, qforkcow3exec, qcompose compose-window, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.154.0 -> 3.155.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = keys via QEMU's hardware PS/2 controller, a keyboard driver feeding g_inring at boot is the bare-metal piece) + pushed origin/master
- [x] memory file updated
