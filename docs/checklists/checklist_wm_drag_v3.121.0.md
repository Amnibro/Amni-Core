# Checklist — v3.121.0: real evdev pointer drag (grab a title bar, drag the window)

- [x] Scan WM (g_wins/g_wbuf/wm_composite/efi_wm_present/click/move/poll) + inputtest evdev format (24-byte input_event {time@0,type u16@16,code u16@18,value i32@20})
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_drag_v3.121.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.121.bak)
- [x] efi_syscalls.c: drag state (g_ptr_x/y, g_dragging, g_drag_win, g_drag_dx/dy) + wm_drag_move + wm_input state machine (EV_ABS X/Y update+move; EV_KEY BTN_LEFT 0x110 press hit-tests title bar -> start drag + raise/focus; release -> end)
- [x] efi_syscalls.c: AMNI_WM_INJECT ioctl 0x41570006 {type,code,value} -> wm_input (SEPARATE path, NOT g_inring -> inputtest untouched)
- [x] wmrealdrag.c (present window; inject ABS X=60,Y=50 + BTN press + ABS X=200,Y=150 + BTN release; readback the window at the new pos) + build.sh recipe + build_all.sh staging
- [x] qwmrealdrag.ps1 (serial, port 55662) + qwmrealdrag_shot.ps1 (screendump, port 55663/55664)
- [x] Build clean; wmrealdrag staged
- [x] VERIFIED `linux /wmrealdrag`: wmrealdrag-17 window-followed-evdev-pointer + exit 0 (window dragged (40,40)->(180,140) by press-on-titlebar+motion+release; readback: GREEN at new pos, old pos cleared)
- [x] SCREENSHOT delivered: dragged window at lower-right with focused orange title bar
- [x] NO regression: wmdrag (uses WM present/move) True; node True/True; boot_smoke PASS (separate input path; existing ioctls + g_inring/inputtest untouched)
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B; inputtest untouched)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.120.0 -> 3.121.0
- [x] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored)
