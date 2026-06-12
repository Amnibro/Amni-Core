# Guardian Council — v3.175.0: title-bar buttons (min / max / close), mouse-driven

Question: the WM has present/move/resize/close/minimize/maximize + dock + click-to-focus + tray clock. The verbs exist but are ioctl-driven. Make them MOUSE-DRIVEN: draw _ [] x buttons at the right of each window's title bar and route a click on them to minimize / maximize / close. A browser/Electron window expects clickable chrome.

## Architect
Window chrome buttons are a frame decoration + a click router. Draw three 16px boxes at the RIGHT of the title bar (close rightmost, then maximize, then minimize) — purely additive pixels on the already-drawn title bar, no geometry/struct change. Route: in efi_wm_click, BEFORE the existing title-bar focus/hit-test, scan the topmost window whose title-bar button box contains the click and dispatch to efi_wm_close / efi_wm_max(toggle) / efi_wm_min. A non-button title-bar click still falls through to the existing focus path. Vote: additive draw + a pre-hit-test button scan in efi_wm_click only.

## Sentinel
The risk is breaking the title-bar DRAG/focus the wm probes test. Two paths exist: efi_wm_click (synthetic CLICK ioctl — qwmclick) and wm_input (real evdev drag — qwmdrag/qwmrealdrag). LEAVE wm_input BYTE-UNCHANGED → qwmdrag/qwmrealdrag are byte-identical, real-mouse drag over the whole title bar still drags. Only efi_wm_click gains a button branch, and only for clicks inside the rightmost 60px AND the 16px-tall button strip (y+4..y+20); qwmclick clicks the CLIENT area (y+50) so it never matches → falls through unchanged. The button draw is additive title-bar pixels (no probe reads title-bar pixels). Vote: YES, efi_wm_click-only, wm_input untouched.

## Scholar
Verify host-side: present window A; far pixel (300,300)=desktop bg; CLICK A's maximize button (computed from returned ox/winw) → (300,300) reads the maximized fill (≠bg) → max button routed; CLICK A's close button (maximized coords) → window gone, (300,300)=bg again AND a CLOSE ioctl on the same id returns cl==0 (already closed by the button) → close button routed; present window B alone, read its client pixel (surface color), CLICK B's minimize button → client pixel = bg (hidden) → min button routed. Assert all three. Screenshot shows windows wearing _ [] x chrome. Vote: max+close+min readback + screenshot.

## Engineer
wm_draw_btns(fb,stride,W,H,i): three colored boxes (red close / blue max / amber min) at x+winw-(k+1)*20, y+4, 16×16, each with a dark glyph (X / square / bar). Call it at the end of wm_draw_one + wm_draw_one_to (front + back buffer). efi_wm_click: a button scan {bxs=x+winw-(k+1)*20; sx∈[bxs,bxs+16) && sy∈[y+4,y+20)} → ba=close/max/min on the topmost hit → dispatch + return, placed AFTER the dock + taskbar branches and BEFORE the window hit-test. No new ioctl (mouse-driven, reuses CLICK 0x41570002). Vote: one draw helper + one scan block + one prog.

## Pathfinder
Clickable window chrome is the last missing piece of a "feels like a desktop" WM — present/move/resize + drag + dock + tray clock + now MOUSE-DRIVEN min/max/close on every window. A browser or Electron app's title bar expects exactly this. Vote: ship it, marker wmbtn-17, screenshot showing the chrome.

## Verdict — UNANIMOUS
Ship title-bar buttons (marker `wmbtn-17`): `wm_draw_btns` draws _ [] x at the right of each window's title bar (front + back buffer, additive); `efi_wm_click` gains a button scan BEFORE the existing focus/hit-test that routes a button click to efi_wm_min / efi_wm_max(toggle) / efi_wm_close. wm_input (real-mouse drag) stays BYTE-UNCHANGED so qwmdrag/qwmrealdrag are byte-identical; qwmclick clicks the client area so it falls through unchanged. wmbtn.c verifies max+close+min via pixel readback + a CLOSE-ioctl cross-check + a screenshot. Honest limitation: buttons respond to the CLICK ioctl path (mouse-driven via the synthetic click route); the real evdev path is left untouched to protect the drag probes. Revert to backup on any break.
