# Checklist — v3.174.0: window maximize / restore (a core desktop verb)

- [x] Scan: WM is a usable desktop (dock + click-to-focus + tray clock); add MAXIMIZE/RESTORE -- fill the desktop above the dock + restore prior geometry (GUI push, a browser/Electron verb)
- [x] Guardian council (docs/guardian_councils/guardian_council_dockmax_v3.174.md) — unanimous, additive, non-maxed byte-identical
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.174.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: g_wins struct += maxed + sx/sy/sw/sh/swinw/swinh (existing fields unchanged); the client-draw in wm_draw_one + wm_draw_one_to -> g_wins[i].maxed ? wm_pack(245,247,250) : (existing g_wbuf path) [maxed=0 BYTE-IDENTICAL]
- [x] efi_syscalls.c: efi_wm_max(id,state) -- maximize: save geometry (sx/sy/sw/sh/swinw/swinh) + set x=0,y=0,winw=g_fb_w,winh=g_fb_h-28,w=winw-2bw,h=winh-tb-bw + maxed=1; restore: revert + maxed=0; bump z + focus all-others-off + wm_composite. Maximized window stops at H-28 -> dock + tray clock stay visible
- [x] efi_syscalls.c: gated ioctl 0x41570010 {id,state} -> efi_wm_max (0x4157000F is input-push, 0x41570010 was free before the COW probes at 0x41570011)
- [x] dockmax.c: present a window "Max" at (40,40); before=px(300,300) [desktop bg, window small]; maximize (0x41570010 id,1) -> maxed=px(300,300) [window fill]; restore (id,0) -> after=px(300,300) [bg]; ok = id>=0 && before==after && maxed!=before; marker `dockmax-17 ...`; re-maximize (for screenshot) + PARK + build.sh + build_all.sh staging
- [x] qdockmax.ps1 (serial, port 55886) + qdockmax_shot.ps1 (screenshot, 55888/55890)
- [x] Build clean: build_all.sh (BOOTX64.EFI 791552 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /dockmax`: `dockmax-17 window-maximize-fills-desktop-above-dock + restore ok` + RESULT True (maximize: px(300,300) bg->fill; restore: fill->bg)
- [x] SCREENSHOT delivered to the maintainer (build/dockmax.png 1920x1440): the "Max" window filling the desktop above the dock, dock + clock still visible at the bottom
- [x] NO regression (KERNEL/WM change, additive; verify broad): qwmcc wm-cc + qwmresize wm-resize + qwmmin wm-min + qdocktray docktray-17 all True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, clean -- ESP untouched during qreg)
- [x] CHANGELOG + arch-map updated
- [x] VERSION bump 3.173.0 -> 3.174.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = window maximize/restore [frame fills the desktop above the dock; client is a solid fill since g_wbuf is capped]) + pushed origin/master
- [x] memory file updated
