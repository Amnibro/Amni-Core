# Guardian Council — v3.148.0: drag a launched app's title bar to move it

**Question:** v3.147 made launched apps raise on click. Now make them MOVABLE: grab a launched app's title bar and drag it across the desktop. Compose the multi-app launch with the WM's existing evdev drag (wm_input + AMNI_WM_INJECT) — without a kernel change.

## Architect
The WM already has a drag state machine (wm_input: EV_ABS sets the pointer, BTN_LEFT press hit-tests title bars + grabs with an offset, pointer motion re-places the window). wmrealdrag proves it on a self-presented window. The new composition: launch a real app, then inject the same press/move/release evdev sequence onto its title bar and verify the window's pixels move from the old position to the new one. **Vote: launch + inject-drag, zero kernel change.**

## Sentinel
Pure userspace → node/boot/claude safe (verify git clean). The drag uses AMNI_WM_INJECT (0x41570006), a SEPARATE path from the live g_inring (so inputtest is untouched). The injected press must land in the app's title band (y < window.y + tb + bw). **Vote: yes; grab point in the title bar, re-verify wmrealdrag + the desktop probes.**

## Scholar
wm_input's math: at press `g_drag_dx = ptr_x - window.x`; on motion `window.x = ptr_x - g_drag_dx`. So grabbing the app at (220,210) over a window at (200,200) gives offset (20,10); moving the pointer to (380,330) places the window at (360,320). The verification reads the old client point (red before, cleared after) and locates the window's red at its new position — a scan found it at (364,348), matching the predicted content corner (362,346). **Vote: yes; the move is exactly the documented drag math, readback-confirmed.**

## Engineer
deskdrag.c (cow2): launch menuapp 1 (red@200,200); yield to present; read the old client (248,248) = red; inject EV_ABS (220,210) + BTN_LEFT press (grab title) + EV_ABS (380,330) + release; scan for the window's red at its new home + re-read the old point (now cleared). ok = launched + old-was-red + new-found + old-cleared. Marker deskdrag-17 + a screendump of the window at its new position. **Vote: yes; a scan locates the moved window robustly.**

## Pathfinder
Move-by-drag is the last basic window verb a user needs — raise, then rearrange. With launch + coexist + raise + drag, Amni-Core's desktop has the full window-management vocabulary a person uses to lay out a browser, an editor, and a chat. The binaries get bigger from here; the desktop mechanics are done. **Vote: yes — the window-management story is complete for 2D.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace drag-a-launched-app demo. Launch an app, inject a title-bar press/move/release, and verify the window's pixels moved (old client red→cleared, new position located by scan) + a screenshot. No kernel change. Honest note: the drag is driven by injected evdev events (AMNI_WM_INJECT), the same path a real pointer device would feed; the verification scans for the window's new position rather than asserting one fixed pixel.
