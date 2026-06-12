# Checklist — v3.154.0: a real PS/2 keyboard driver (physical keys reach Linux programs)

- [x] Scan: v3.152/153 terminal on INJECTED keys; make PHYSICAL keys work; kernel already reads PS/2 scancodes into ps2_kbuf (desktop loop only) but never into g_inring; bridge = poll port 0x60 on-demand when a Linux program reads /dev/input
- [x] Guardian council (docs/guardian_councils/guardian_council_wmkey_v3.154.md) — unanimous, on-demand poll gated to FK_INPUT read
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.154.bak BEFORE editing
- [x] efi_syscalls.c: amni_inb() + amni_kbd_ps2_poll() (drain port 0x60: while inb(0x64)&1 -> if aux(bit5) discard inb(0x60); else d=inb(0x60); skip releases(d&0x80); push EV_KEY(1,d&0x7F,1) to g_inring; limit 64); called at the START of the FK_INPUT read AND in efi_fd_readable(FK_INPUT). No-op when no keys (inb(0x64)&1==0)
- [x] wmkey.c (present 160x120 console; open /dev/input/event0; drain the synthetic open-event; busy-read loop [guard 4M] collecting EV_KEY presses, echo each "ky NNN" + count; ok = id>=0 + ifd>=0 + cnt>=3) + build.sh recipe + build_all.sh staging
- [x] qwmkey.ps1 (serial 55820 + monitor 55822: launch `linux /wmkey`, send `sendkey a/s/d/f/ret` via the monitor while wmkey polls) + qwmkey_shot.ps1 (serial 55824 + monitor 55826 + screendump)
- [x] Build clean: build_efi.sh (BOOTX64.EFI 765440 bytes) + build_all.sh (staged wmkey) + fetch_node.sh
- [x] VERIFIED `linux /wmkey` + QEMU sendkey: 5 physical keys (a/s/d/f/Enter) read from /dev/input -> `wmkey-17 real-ps2-keys-to-devinput cnt=05 c0=030` + exit 0 (c0=030=0x1E='a' scancode set 1 confirmed; QEMU i8042 translation-on delivers set 1)
- [x] SCREENSHOT delivered: the received key scancodes rendered in the console
- [x] NO regression (KERNEL change to input read path; verified broad): qwmrepl wmrepl-17 (injected keys still work), qwmrepl2 wmrepl2-17, qcompose compose-window (input ring), qforkcow3exec, qnode True/True
- [x] full qreg ALL-REG-PASS (incl. inputtest evdev) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.153.0 -> 3.154.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = keys sent via QEMU's hardware PS/2 controller, kernel pushes raw set-1 scancodes, scancode->ASCII map is userspace follow-on) + pushed origin/master
- [x] memory file updated
