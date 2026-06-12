# Guardian Council — v3.177.0: drag-to-edge auto-snap (mouse-driven snap)

Question: v3.176 added window snap (left/right half) but only via the snap ioctl. Make it MOUSE-DRIVEN, Aero-Snap style: drag a window's title bar to the left or right screen edge and release → it auto-snaps to that half. The interaction a real desktop user expects.

## Architect
The drag machinery already exists (wm_input: BTN_LEFT down on a title bar grabs the window, pointer moves drag it, BTN_LEFT up releases). Auto-snap is one check on RELEASE: if the pointer is near the left/right screen edge, call efi_wm_snap(drag_win, side) before clearing the drag state. No new verb, no new ioctl — it composes the existing drag path with the existing efi_wm_snap. Vote: a release-time edge check that calls efi_wm_snap.

## Sentinel
The ONLY risk is the drag probes (qwmrealdrag/qwmdrag) that exercise wm_input. The edge trigger MUST be a tiny strip (x<16 or x>W-16) so a normal drag-and-release in the body of the screen never triggers it. qwmrealdrag releases at x=200 (far from both edges) → es=0 → no snap → then clears drag state exactly as before → BYTE-BEHAVIOR-IDENTICAL. The grab branch is untouched. efi_wm_snap is already proven (v3.176). Vote: YES, but the threshold must be small and the release path must fall through to the same state-clear when no edge is hit.

## Scholar
Verify host-side via REAL injected evdev: present a window; record a right-half pixel = bg. Inject a drag — pointer onto the title bar, BTN_LEFT down (grab), pointer to x=5 (left edge), BTN_LEFT up (release) → the window auto-snaps left. Read a left-half pixel (100,400) = fill (a snapped full-height window reaches there; a merely-moved 100×70 window would NOT) + the right-half pixel still bg. Assert leftfill && rightbg. Then drag a second window to the right edge for a screenshot of two windows tiled by drag. Vote: injected-drag readback (the fill at y=400 proves snap, not move) + screenshot.

## Engineer
wm_input release branch (the `:` arm of `value ? grab : release`): before `g_dragging=0; g_drag_win=-1`, add `(g_dragging && g_drag_win valid) ? ({ int es=(g_ptr_x<16)?1:(g_ptr_x>W-16?2:0); es?efi_wm_snap(g_drag_win,es):0; }):0;`. Forward-declare efi_wm_snap (it is defined after wm_input). No new ioctl. wmdragsnap.c injects the drag via the existing INPUT-inject ioctl 0x41570006. Vote: a ~one-line release-branch addition + a forward decl + one prog.

## Pathfinder
Drag-to-edge snap is THE gesture that makes a tiling desktop feel alive — it's how every modern OS tiles windows. With present/move/resize/close/minimize/maximize/snap + the dock + click-to-focus + tray clock + clickable chrome + now mouse-driven edge-snap, the WM has the interaction set of a real desktop. Vote: ship it, marker wmdragsnap-17, screenshot the dragged tile.

## Verdict — UNANIMOUS
Ship drag-to-edge auto-snap (marker `wmdragsnap-17`): the wm_input BTN_LEFT-release branch checks whether the pointer is within 16px of the left/right screen edge while dragging and, if so, calls the proven efi_wm_snap(drag_win, side) before clearing the drag state. No new ioctl (composes the existing drag + snap). The trigger is a tiny edge strip → a normal drag-and-release in the screen body is BYTE-BEHAVIOR-IDENTICAL → qwmrealdrag/qwmdrag/qwmclick unaffected. wmdragsnap.c injects a real evdev drag to the left edge and verifies the auto-snap by pixel readback (the fill at y=400 proves snap, not a mere move) + a screenshot of two windows tiled by drag. Re-verify qwmrealdrag/qwmdrag/qwmclick/qwmsnap/qdockmax/qwmbtn + all wm probes. Revert to backup on any break.
