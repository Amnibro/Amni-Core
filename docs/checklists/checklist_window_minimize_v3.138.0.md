# Checklist — v3.138.0: window minimize/restore

- [x] Scan: g_wins struct, wm_draw_one (front) + wm_draw_one_to (back buffer) both render windows; both already skip used=0
- [x] Guardian council (docs/guardian_councils/guardian_council_window_minimize_v3.138.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.138.bak from committed v3.137)
- [x] efi_syscalls.c: g_wins[].hidden field; efi_wm_min(id,state) (set hidden; on hide drop focus if focused; on restore raise z; wm_composite); AMNI_WM_MIN ioctl 0x4157000E {id,state}; wm_draw_one + wm_draw_one_to early-return if hidden; efi_wm_present resets hidden=0
- [x] wmmin.c (present A green + B red, move B to (40,150); snapshot A=green/B=red; minimize B -> B!=red & A=green; restore B -> B=red & A=green; assert all four; then minimize B again for the screenshot) + build.sh recipe + build_all.sh staging
- [x] qwmmin.ps1 (serial, port 55728) + qwmmin_shot.ps1 (screendump, ports 55729/55730)
- [x] Build clean (kernel build_efi.sh)
- [x] VERIFIED `linux /wmmin`: wmmin-17 window-minimized-then-restored + exit 0 (B disappears on minimize, A stays; B reappears on restore)
- [x] SCREENSHOT delivered: window B minimized (only green window A visible, desktop showing where B was)
- [x] NO regression (single-probes): boot PASS; wmclose-17, wmown-17, wmdrag-17, wmtwo-17, wmansi-17 (wm_draw_one/_to skip only affects hidden windows)
- [x] full qreg ALL-REG-PASS (True, clean 1132B solo run) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.137.0 -> 3.138.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (AMNI_WM_MIN minimize/restore; WM verb set complete)
