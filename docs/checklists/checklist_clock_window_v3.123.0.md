# Checklist — v3.123.0: a live clock window, and WM windows made VISIBLE on the desktop

- [x] Scan: clock_gettime(228) RTC-anchored live + nanosleep(35) no-op -> busy-wait; AMNI_WM_TEXT draws over (no clear); WM g_wins draws to FRONT buffer but desktop bb->flip erases it
- [x] Guardian council (docs/guardian_councils/guardian_council_clock_window_v3.123.md)
- [x] Back up revert targets (backups/{efi_syscalls.c,efi_main.c}.v3.123.bak)
- [x] efi_syscalls.c: efi_wm_fill + AMNI_WM_FILL ioctl 0x41570008 {id,rx,ry,w,h,color} (clear a surface rect in g_wbuf + wm_composite)
- [x] efi_syscalls.c: amni_wm_blit(dst,stride,W,H) + wm_draw_one_to -- composite used g_wins onto an arbitrary buffer (back-to-front by z, draw-on-top, no full-screen clear, no-op when no windows)
- [x] include/amni_core/efi_syscalls.h: declare amni_wm_blit
- [x] efi_main.c: call amni_wm_blit(c->bb,c->stride,c->w,c->h) in the main render loop before gfx_flip -> WM windows now blitted onto the desktop back buffer = VISIBLE + persistent
- [x] clockwin.c (present 160x50; loop 3x {now()->HH:MM:SS, FILL clear, TEXT draw, busy-wait ~1s}; readback >=15 white glyph pixels in fb time region + live-tick secf>sec0; HOLD final frame ~5s) + build.sh recipe + build_all.sh staging
- [x] qclockwin.ps1 (serial, port 55668) + qclockwin_shot.ps1 (screendump, ports 55669/55670)
- [x] Build clean (kernel: build_efi.sh, amni_wm_blit linked; clockwin built+staged)
- [x] VERIFIED `linux /clockwin`: clockwin-17 time=23:52:45 ticked + exit 0 (live wall-clock, seconds changed across frames, >=15 white glyph pixels read back from the real GOP framebuffer)
- [x] SCREENSHOT delivered: a WM window with title bar + live clock HH:MM:SS composited onto the desktop (genuinely VISIBLE, not just readback)
- [x] NO regression (single-probes): node True/True; wmtext-17 True; wmdrag-17 True; forkcow3win two-managed-windows True; dupwrite-ok-17 True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.122.0 -> 3.123.0
- [ ] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored)
- [ ] memory file updated (FILL ioctl + amni_wm_blit visible-windows finding)
