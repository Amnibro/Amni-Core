# Guardian Council — v3.176.0: window snap left/right half

Question: the WM has present/move/resize/close/minimize/maximize + dock + click-to-focus + tray clock + clickable title-bar buttons. Add window SNAP — tile a window to the LEFT or RIGHT half of the desktop above the dock (and restore). The tiling verb a multi-window desktop (browser beside an editor) expects.

## Architect
Snap is maximize's sibling: instead of filling the whole desktop above the dock, fill exactly half. Left = x=0,winw=W/2; right = x=W/2,winw=W/2; both y=0,winh=H-28. Save prior geometry (reuse the sx/sy/sw/sh/swinw/swinh fields maximize already uses — a window is never both maxed and snapped) so restore is exact. A `snapped` state (0=none,1=left,2=right) tracks it. Vote: efi_wm_snap reusing the saved-geometry slots + a snapped flag.

## Sentinel
The struct gains ONE int (`snapped`); all existing fields unchanged. The client-draw fill condition becomes `(maxed||snapped) ? solidfill : g_wbuf` — for maxed=0 && snapped=0 (every existing window/probe) it is BYTE-IDENTICAL. efi_wm_snap is a NEW gated ioctl (0x41570020, free). efi_wm_max is NOT touched → the dockmax probe is byte-identical. The save-geometry guard `(!snapped && !maxed)` prevents clobbering the original geometry on a left→right re-snap. The snapped window stops at H-28 so the dock + tray clock stay visible. Vote: YES, additive, non-snapped byte-identical, efi_wm_max untouched.

## Scholar
Verify host-side: present a window; read a left-half client pixel (100,400) + a right-half pixel (W*3/4,400) = both desktop bg (the small window doesn't reach y=400). Snap LEFT → left pixel fills (≠bg) + right pixel still bg. Snap RIGHT → left pixel bg + right pixel fills (mirror). Restore → left pixel bg again. Assert leftok && rightok && restok. Then snap two windows (Left + Right) for a screenshot showing them tiled side-by-side. Vote: left/right/restore readback + a two-window tiled screenshot.

## Engineer
g_wins += `int snapped`. efi_wm_snap(id,side): side 1/2 → save geometry if entering from normal, set the half-geometry (x, winw=W/2, winh=H-28, w=winw-2bw, h=winh-tb-bw), snapped=side, maxed=0; side 0 → revert from saved + snapped=0. Bump z + focus + composite. Client draw (wm_draw_one + wm_draw_one_to): `(maxed||snapped) ? wm_pack(245,247,250) : g_wbuf`. New ioctl 0x41570020 {id,side}. wmsnap.c presents, snaps L, snaps R, restores, asserts, then tiles two windows + parks. Vote: one verb + one ioctl + a two-token draw change + one prog.

## Pathfinder
Side-by-side tiling is what makes a multi-window desktop USABLE — a browser next to Claude Desktop, a terminal next to an editor. With present/move/resize/close/minimize/maximize/SNAP + the dock + click-to-focus + tray clock + window chrome, the WM has the full tiling/floating verb set of a real desktop. Vote: ship it, marker wmsnap-17, screenshot the two halves.

## Verdict — UNANIMOUS
Ship `efi_wm_snap` (marker `wmsnap-17`): a window snaps to the left or right half of the desktop above the dock (saving prior geometry, reusing maximize's saved-geometry slots since a window is never both maxed and snapped) and restores; the client is a solid fill (the surface is capped, same honest limit as maximize). Gated behind ioctl 0x41570020; the fill-aware client draw is byte-identical for non-maxed non-snapped windows; efi_wm_max is untouched so dockmax stays byte-identical; the snapped window stops at the dock so it + the clock stay visible. wmsnap.c verifies (snap-L fills left/bg right, snap-R mirrors, restore=bg) + a screenshot shows two windows tiled. Re-verify wmclick/wmdrag/wmrealdrag/dockmax/wmbtn/wmmin/wmresize + all wm probes. Revert to backup on any break.
