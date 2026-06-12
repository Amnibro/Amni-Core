# Checklist — v3.139.0: a taskbar of minimized windows

- [x] Scan: v3.138 minimize hides a window with no recovery path; wm_composite (front) + amni_wm_blit (back) both render the WM; titles g_wtitle exist
- [x] Guardian council (docs/guardian_councils/guardian_council_taskbar_v3.139.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.139.bak from committed v3.138)
- [x] efi_syscalls.c: wm_taskbar(fb,stride,W,H) draws a button (88x22 at 8+n*92,8) + kgo_text title per used&&hidden window; called at the end of wm_composite (front g_fb_*) AND amni_wm_blit (back dst); no-op when nothing is minimized
- [x] wmtask.c (present a 120x70 window; AMNI_WM_TITLE "Min1"; barwhite() before=0; AMNI_WM_MIN(hide); barwhite() after>=20 = title in the taskbar) + build.sh recipe + build_all.sh staging
- [x] qwmtask.ps1 (serial, port 55732) + qwmtask_shot.ps1 (screendump, ports 55733/55734)
- [x] Build clean (kernel build_efi.sh)
- [x] VERIFIED `linux /wmtask`: wmtask-17 minimized-window-in-taskbar after=268 + exit 0 (taskbar region 0 white before minimize, 268 after = "Min1" button drawn)
- [x] SCREENSHOT delivered: a taskbar button reading "Min1" (white on gray)
- [x] NO regression (single-probes): boot PASS; wmmin-17, wmclose-17, wmtitle-17, wmtwo-17, wmdrag-17 (taskbar is a no-op with no minimized windows; sits at y 8..30 clear of windows)
- [x] full qreg ALL-REG-PASS (True, clean 1132B solo run) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.138.0 -> 3.139.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (taskbar of minimized windows)
