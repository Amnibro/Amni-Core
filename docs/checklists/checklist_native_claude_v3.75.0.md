# Checklist — v3.75.0: Linux input via evdev /dev/input/event0

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.75.md)
- [x] Backups → backups/{linuxabi.c,efi_syscalls.c}.v3.75.0.bak
- [x] FK_INPUT fd kind + static g_inring (32 × 24B input_event) + inring_push(type,code,value)
- [x] open /dev/input/event0 → FK_INPUT fd + inject synthetic EV_KEY(30,1)+EV_SYN(0,0) for headless verification
- [x] read FK_INPUT → drain whole 24B events from ring; EAGAIN(-11)/0 when empty
- [x] readable branch (ring non-empty); close no-free branch
- [x] ioctl EVIOCGVERSION(0x80044501)→0x010001; EVIOCGNAME→"amni-input"; others minimal/0 (via the fb_ioctl-style hook or a new input ioctl path)
- [x] programs/inputtest.c (open /dev/input/event0 → EVIOCGVERSION → read 24B event → verify type==1,code==30,value==1 → inputtest-ok-17) + build.sh + build_all staging
- [x] VERIFY: inputtest-ok-17, exit 0, ENOSYS none
- [x] Add inputtest to qreg
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS, qrg recursive=True
- [x] HONEST: evdev READ PATH + struct verified via synthetic event; live PS2/USB-event routing scoped
- [x] changelog + node_plan + arch-map + version 3.75
- [ ] commit + push + ScheduleWakeup ≈90s
