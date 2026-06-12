# Checklist — v3.124.0: windows can be closed (the missing WM verb)

- [x] Scan: WM toolkit (present/click/move/poll/inject/text/fill) has no close; windows leak in g_wins; v3.123 bb-blit skips used=0 slots
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_close_v3.124.md)
- [x] Back up revert targets (backups/{efi_syscalls.c,efi_main.c}.v3.124.bak)
- [x] efi_syscalls.c: efi_wm_close(id) (free slot + pass focus to topmost remaining + wm_composite) + efi_wm_count() + AMNI_WM_CLOSE ioctl 0x41570009 {id -> closed@4, count@8}
- [x] wmclose.c (present A green + B red; readback A-only==green, B-only==red; close B; assert count 2->1, A-only==green, B-only!=red) + build.sh recipe + build_all.sh staging
- [x] qwmclose.ps1 (serial, port 55672) + qwmclose_shot.ps1 (screendump, ports 55673/55674)
- [x] Build clean (kernel: build_efi.sh; wmclose built+staged)
- [x] VERIFIED `linux /wmclose`: wmclose-17 closed-window-removed kept-one + exit 0
- [x] SCREENSHOT delivered: only window A (green) remains; the red window B is gone
- [x] NO regression (single-probes): clockwin-17 True; wmtext-17 True; wmdrag-17 True; node True/True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.123.0 -> 3.124.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (CLOSE ioctl + close verb)
