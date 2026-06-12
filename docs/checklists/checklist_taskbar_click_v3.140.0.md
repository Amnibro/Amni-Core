# Checklist — v3.140.0: click a taskbar button to restore

- [x] Scan: v3.139 taskbar shows minimized windows but is passive; efi_wm_click hit-tests windows; taskbar buttons at (8+n*92,8)-(+88,30)
- [x] Guardian council (docs/guardian_councils/guardian_council_taskbar_click_v3.140.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.140.bak from committed v3.139)
- [x] efi_syscalls.c: efi_wm_click gained a taskbar hit-test at the start (y 8..30, x>=8, (sx-8)%92<88 -> button n=(sx-8)/92 -> find n-th used&&hidden window -> unhide + raise z + focus + wm_composite); the normal window hit-test now excludes hidden windows
- [x] wmclickr.c (present blue window, AMNI_WM_TITLE "App1", read surface=blue; AMNI_WM_MIN(hide) -> surface != blue; AMNI_WM_CLICK(20,18,1) on the taskbar button -> surface == blue again; assert the cycle) + build.sh recipe + build_all.sh staging
- [x] qwmclickr.ps1 (serial, port 55736) + qwmclickr_shot.ps1 (screendump, ports 55737/55738)
- [x] Build clean (kernel build_efi.sh)
- [x] VERIFIED `linux /wmclickr`: wmclickr-17 taskbar-click-restored-window + exit 0 (window minimized then restored by a taskbar-button click)
- [x] SCREENSHOT delivered: the restored "App1" window (blue)
- [x] NO regression (single-probes): boot PASS; wmclick-17, wmdrag-17 (window clicks at y 40+ still route to the normal hit-test), wmtask-17, wmmin-17, wmclose-17
- [x] full qreg ALL-REG-PASS (running) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.139.0 -> 3.140.0
- [x] commit a2fe532 (NO coauthor trailer) + pushed origin/master
- [x] memory file updated (taskbar click-to-restore)
