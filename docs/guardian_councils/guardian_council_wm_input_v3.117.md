# Guardian Council — v3.117.0: WM input routing — clicks hit-test to a window + focus + local coords

Question: v3.116 gave WM-managed windows, but static. A usable desktop routes a CLICK to the window under it, focuses that window, and tells the app where (in its own coords) it was clicked. Make the windows interactive.

## Architect
The WM already places windows (efi_wm_present assigns x,y, knows w,h). Add a small window table `g_wins[8]{used,x,y,w,h,tb,bw,winw,winh,cx,cy,btn,focused}` + a focus index `g_wm_focus`. efi_wm_present registers each window (returns an id) and makes it focused (focus follows the newest window). Two new ioctls on /dev/fb0: `AMNI_WM_CLICK` (0x41570002, {sx,sy,btn}) → `efi_wm_click` hit-tests (topmost-first) → the hit window becomes focused, the click is stored in WINDOW-LOCAL coords (sx-x, sy-y); `AMNI_WM_POLL` (0x41570003, {id} → {focused,cx,cy,btn}) lets a process read its window's state. Focus is shown visually: a `wm_titlebar(idx,foc)` redraws the title bar ORANGE (focused) / BLUE (unfocused).

## Sentinel
Additive to the v3.116 fb-ioctl path: efi_wm_present gained an `oid` out-param (only caller updated) + two new ioctl req numbers; the existing 0x4600/0x4602/0x41570001/input/mmap paths are unchanged. The window table is bounded (8). Hit-test + focus + the title-bar redraws are pure framebuffer writes (clipped). VERIFY node + boot + fbtest + inputtest + compose + forkcow3win (uses efi_wm_present) + the fork probes stay green.

## Scholar
The probe `linux /wmclick`: a process presents two windows (A GREEN, then B RED on top — B focused on present); injects a click at A's coords (ax+30, ay+50, btn 1); polls both. The click hit-tests to A → A becomes focused (BLUE→ORANGE title bar), B loses focus; A's poll returns focused=1, local (30,50), btn=1; B's poll returns focused=0. `wmclick-17 click-routed-to-focused-window` + exit 0. A screendump (cropped+2x) shows A's title bar orange + B's blue — focus moved by the click. HONEST: the focus-redraw is naive about z-order (it can overwrite an overlapping window's body in the cascade overlap) — the poll/routing is correct; clean clipping/z-order is a next-step.

## Engineer
efi_syscalls.c: g_wins table + g_wm_focus + wm_titlebar (focus highlight) + efi_wm_present (+oid, register, focus-on-present) + efi_wm_click (hit-test + focus + local coords) + efi_wm_poll + the 0x41570002/0x41570003 ioctls. wmclick.c (present 2 windows + click A + poll both) + build.sh + build_all.sh staging + qwmclick.ps1 + qwmclick_shot.ps1.

## Pathfinder
This is the leap from "windows on screen" to "windows you can click": a click finds the right window, focuses it, and arrives at the app in local coordinates — the core of every event loop. Combined with the windowing + concurrent-process arc, Amni-Core now has the makings of an interactive desktop. Next: route REAL evdev pointer events (not an injected ioctl) through the same hit-test, drag-to-move/raise (z-order), then a redrawing app event loop.

## Decision
UNANIMOUS: ship WM input routing. VERIFIED `wmclick-17 click-routed-to-focused-window` + exit 0 (click hit-tested to A, focus moved B→A, local coords (30,50) reported, B unfocused) + a focus-highlight screenshot delivered. Additive to the fb-ioctl path; NO regression (node True/True, boot PASS, forkcow3win True, qreg ALL-REG-PASS). Shipped v3.117.0.
