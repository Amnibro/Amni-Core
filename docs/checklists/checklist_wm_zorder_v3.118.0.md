# Checklist — v3.118.0: WM z-order compositing + raise-on-click + move/drag (fixes the v3.117 z-order limitation)

- [x] Scan v3.117 WM (efi_wm_present/click/poll + g_wins) + the honest z-order limitation
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_zorder_v3.118.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.118.bak)
- [x] efi_syscalls.c: g_wbuf[8][160*120] per-window surface store + g_wz z-counter + z field in g_wins
- [x] efi_syscalls.c: wm_draw_one (clipped window blit from g_wbuf) + wm_composite (clear desktop bg + draw all back-to-front by z) -- replaces the old wm_titlebar direct-draw
- [x] efi_syscalls.c: efi_wm_present (store surface into g_wbuf + composite); efi_wm_click (raise hit window z=g_wz++ + composite, topmost-by-z hit-test); efi_wm_move (re-place + composite) + the 0x41570004 ioctl
- [x] wmdrag.c (present A+B overlapping; read overlap [B on top]; click A [raise]; read overlap [A on top]; move B; read B new + old pos) + build.sh recipe + build_all.sh staging
- [x] qwmdrag.ps1 (serial, port 55654) + qwmdrag_shot.ps1 (screendump, port 55656/55657)
- [x] Build clean; wmdrag staged
- [x] VERIFIED `linux /wmdrag`: wmdrag-17 z-order-raise+move-recomposited + exit 0 (overlap RED->GREEN on raise; B surface at new pos==RED, old pos!=RED cleared to bg)
- [x] SCREENSHOT delivered: GREEN window focused on top + RED window moved lower-right on a dark desktop
- [x] NO regression: wmclick (uses efi_wm_present) True; forkcow3win (cow2 present) True; node True/True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.117.0 -> 3.118.0
- [x] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored)
