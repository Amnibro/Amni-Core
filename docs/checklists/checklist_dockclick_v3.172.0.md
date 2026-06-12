# Checklist — v3.172.0: dock click-to-focus (the dock becomes an interactive taskbar)

- [x] Scan: v3.171 added a passive bottom dock; make it INTERACTIVE -> click a dock cell raises+focuses the n-th window (GUI push, not fork padding)
- [x] Guardian council (docs/guardian_councils/guardian_council_dockclick_v3.172.md) — unanimous, dock-region branch first, existing click paths unchanged
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.172.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: efi_wm_click gains a FIRST branch -- if (g_fb_h>=28 && sy>=g_fb_h-28 && sx>=8 && (sx-8)%128<120): n=(sx-8)/128; find the n-th USED window (g_wins index order, same as the dock draw order); un-hide + z=g_wz++ + focus + wm_composite + return. Top minimized-taskbar branch (sy8-30) + window hit-test UNCHANGED
- [x] dockclick.c: present A (surf VA=0xFF00FF00) + B (surf VB=0xFFFF0000); AMNI_WM_MOVE B to (40,40) overlapping A (B on top, higher z); before=client px(47,71) [(40,40) window client at (42,66)]; AMNI_WM_CLICK (18, H-14, 1) = A's dock cell n0; after=px(47,71); ok = idA>=0 && idB>=0 && before==VB && after==VA; marker `dockclick-17 dock-cell-click-raised-window before=B after=A`; PARK + build.sh + build_all.sh staging
- [x] qdockclick.ps1 (serial, port 55874) + qdockclick_shot.ps1 (screenshot, 55876/55878)
- [x] Build clean: build_all.sh (BOOTX64.EFI 790528 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /dockclick`: `dockclick-17 dock-cell-click-raised-window before=B after=A` + RESULT True (clicking A's dock cell raised A to the front over B -- the overlap client pixel went VB->VA)
- [x] SCREENSHOT delivered to the maintainer (build/dockclick.png 1920x1440): green Alpha raised over red Beta after the dock-cell click, both cells in the bottom dock
- [x] NO regression (KERNEL/WM change, additive; verify broad): qwmclick wm-click-routing + qwmclickr + qwmtask wm-task-17 + qwmdock wmdock-17 all True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, clean -- ESP untouched during qreg)
- [x] CHANGELOG + arch-map updated
- [x] VERSION bump 3.171.0 -> 3.172.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = the dock is now interactive [click-to-raise/focus]; a real clickable taskbar) + pushed origin/master
- [x] memory file updated
