# Checklist — v3.117.0: WM input routing (clicks hit-test to a window + focus + local coords)

- [x] Scan v3.116 efi_wm_present + the fb-ioctl path + the input ring (g_inring / FK_INPUT)
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_input_v3.117.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.117.bak)
- [x] efi_syscalls.c: g_wins[8] window table {used,x,y,w,h,tb,bw,winw,winh,cx,cy,btn,focused} + g_wm_focus
- [x] efi_syscalls.c: wm_titlebar(idx,foc) focus highlight (orange focused / blue unfocused)
- [x] efi_syscalls.c: efi_wm_present (+oid out-param, register window, focus-on-present, unfocus prev) + the 0x41570001 ioctl writes out_id @a+24
- [x] efi_syscalls.c: efi_wm_click (topmost-first hit-test -> focus change + window-LOCAL click coords) + efi_wm_poll (returns {focused,cx,cy,btn}) + ioctls 0x41570002 (click) / 0x41570003 (poll)
- [x] wmclick.c (present A GREEN + B RED; inject click at A coords; poll both) + build.sh recipe + build_all.sh staging
- [x] qwmclick.ps1 (serial, port 55651) + qwmclick_shot.ps1 (screendump, port 55652/55653)
- [x] Build clean; wmclick staged
- [x] VERIFIED `linux /wmclick`: wmclick-17 click-routed-to-focused-window + exit 0 (click hit-tested to A; focus moved B->A; A.focused=1 local (30,50) btn=1; B.focused=0)
- [x] SCREENSHOT (cropped+2x) delivered: A title bar ORANGE (focused) + B BLUE (unfocused)
- [x] HONEST: focus-redraw is naive about z-order (can overwrite an overlapping window's body in the cascade overlap); the poll/routing is correct; clean z-order = next step
- [x] NO regression: forkcow3win (uses efi_wm_present) True; node True/True; boot_smoke PASS (additive ioctls; existing 0x4600/0x4602/0x41570001/input/mmap untouched)
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.116.0 -> 3.117.0
- [x] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored)
