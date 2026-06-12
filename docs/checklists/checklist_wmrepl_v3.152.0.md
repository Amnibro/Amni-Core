# Checklist — v3.152.0: a live-keystroke shell (type a command, Enter runs it)

- [x] Scan: v3.151 scripted session done; add the LAST terminal piece = typed keystrokes -> command line -> Enter runs via sh; the real keyboard ring g_inring (amni_efi_input_push) is read via /dev/input/event0; need a tiny key-inject ioctl for the headless test
- [x] Guardian council (docs/guardian_councils/guardian_council_wmrepl_v3.152.md) — unanimous, one additive ioctl + userspace REPL
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.152.bak BEFORE editing
- [x] efi_syscalls.c: efi_sys_fb_ioctl += `if(req==0x4157000F) amni_efi_input_push((u16)type,(u16)code,value)` {type@0,code@4,value@8} — ONE additive case calling the EXISTING input-push (no existing path touched)
- [x] wmrepl.c (cow2: present 160x120 console; open /dev/input/event0; conwrite "$ " prompt; inject keystrokes for "echo zz5151\n" via the new ioctl 0x4157000F [press+release per char]; loop read /dev/input 24-byte evdev recs -> for each EV_KEY(type1) press(val1): if '\n' run the line else append printable + echo it; runline() = pipe + fork + child dup2(pf1,1)+execve("/bin/busybox",{busybox,sh,-c,linebuf}) + parent read + render; ok = id>=0 + ifd>=0 + Enter handled + li>=8 + rows>=2 + output contains "5151"; linebuf is static/BSS for the exec arg) + build.sh recipe + build_all.sh staging
- [x] qwmrepl.ps1 (serial, port 55808) + qwmrepl_shot.ps1 (screendump, ports 55810/55812)
- [x] Build clean: build_efi.sh (BOOTX64.EFI 765440 bytes) + build_all.sh (staged wmrepl) + fetch_node.sh
- [x] VERIFIED `linux cow2:/wmrepl`: "echo zz5151" typed key-by-key (read from /dev/input), echoed, Enter ran it via sh -> `wmrepl-17 typed-command-ran-in-shell li=11 rows=5 out=1` + exit 0 (11 chars accumulated, output "zz5151")
- [x] SCREENSHOT delivered: the typed "$ echo zz5151" command + its "zz5151" output in the console
- [x] NO regression (KERNEL change to input path; verified broad): qcompose compose-window (input ring), qwmrealdrag wm-real-evdev-drag, qwmclick, qtermsession, qwmsh, qforkcow3exec, qnode True/True, qclaudecli 2.1.112
- [x] full qreg ALL-REG-PASS (incl. inputtest evdev) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.151.0 -> 3.152.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = keystrokes injected by the test carrying ASCII in the EV_KEY code, traverse the real evdev ring; a hardware keyboard driver feeding g_inring is the remaining piece) + pushed origin/master
- [x] memory file updated
