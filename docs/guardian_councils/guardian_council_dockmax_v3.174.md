# Guardian Council — v3.174.0: window maximize / restore (a core desktop verb)

Question: the WM is a usable desktop (dock + click-to-focus + tray clock). Add window MAXIMIZE/RESTORE — fill the desktop above the dock, then restore prior geometry. A verb a browser/Electron window needs.

## Architect
Maximize = set a window's frame geometry to fill the desktop above the dock (x=0,y=0,winw=W,winh=H-28), saving its prior geometry for restore. The compositor already draws the frame from g_wins geometry, so a geometry change naturally maximizes the frame. The catch: the client surface g_wbuf is capped at WSURF_MAX, so a full-screen client can't be the surface — fill the maximized client with a solid color (the window keeps identity via its title bar). Vote: maxed flag + saved geometry + dock-aware fill.

## Sentinel
The struct gains fields (maxed + saved geometry) but existing fields are unchanged. The client-draw change is `g_wins[i].maxed ? solidfill : (existing g_wbuf path)` — for maxed=0 (every existing window/probe) the behavior is BYTE-IDENTICAL. wm_max is a new gated ioctl (0x41570010, free). The maximized window stops at H-28 so the dock + tray clock stay visible. Vote: YES, additive, non-maxed byte-identical.

## Scholar
Verify host-side: present a small window at (40,40); read a far pixel (300,300) = desktop bg (the window doesn't reach there); maximize -> read (300,300) = the maximized window's client fill (!= bg); restore -> read (300,300) = bg again. Assert before==after && maxed!=before. Then re-maximize + screenshot shows the window filling the desktop above the dock. Vote: before/maxed/after readback + screenshot.

## Engineer
g_wins += maxed + sx/sy/sw/sh/swinw/swinh. efi_wm_max(id,state): on maximize save geometry + set fullscreen-above-dock + maxed=1; on restore revert + maxed=0; bump z + focus + composite. Client draw (wm_draw_one + wm_draw_one_to): maxed -> wm_pack(245,247,250) fill. New ioctl 0x41570010 {id,state}. dockmax.c presents, maximizes, verifies, re-maximizes, parks. Vote: one verb + one ioctl + two-line draw change + one prog.

## Pathfinder
Maximize is a fundamental window verb — a browser or Electron app expects to fill the screen. With present/move/resize/close/minimize/maximize + the dock + click-to-focus + tray clock, the WM has the verb set of a real desktop. Vote: ship it, name it dockmax-17 (marker wmmax-17 text), screenshot.

## Verdict — UNANIMOUS
Ship `efi_wm_max` (marker `dockmax-17`): a window maximizes to fill the desktop above the dock (saving prior geometry) and restores; the client is a solid fill (the surface is capped). Gated behind ioctl 0x41570010; the maxed-aware client draw is byte-identical for non-maxed windows; the maximized window stops at the dock so it + the clock stay visible. dockmax.c verifies (before=bg, maxed!=bg, restore=bg) + a screenshot shows the maximized window. Re-verify wmcc/wmresize/wmmin/docktray + all wm probes. Revert to backup on any break.
