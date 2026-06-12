# Guardian Council — v3.179.0: keyboard window-management chords

Question: the WM is mouse-driven (click-to-focus, drag, drag-to-edge-snap, title-bar buttons). Add KEYBOARD window management on the focused window: Super+Left/Right snap, Super+Up maximize, Super+Down restore, Alt+Tab cycle focus. The keyboard verbs a power user expects.

## Architect
Keyboard window management is a modifier-latch + a chord dispatch on EV_KEY. Track g_super_down / g_alt_down from the modifier key events; on a key-down while the modifier is held, dispatch the focused window to the existing efi_wm_snap / efi_wm_max, or cycle g_wm_focus to the next used window. It composes the existing verbs — no new verb, no new ioctl. Vote: a modifier latch + a chord branch in wm_input's EV_KEY path.

## Sentinel
The risk is the keyboard probes (qwmkey/qwmkbsh) that exercise the key path. wm_input currently handles ONLY type1 code 0x110 (BTN_LEFT) — it ignores every other key. The chord must fire ONLY when a modifier latch (set exclusively by KEY_LEFTMETA 125 / KEY_LEFTALT 56) is held AND a specific chord keycode (arrows 103/105/106/108, Tab 15) arrives on key-down. The probes type letters/enter with NO Super/Alt held → the latches stay 0 → no chord → byte-behavior-identical. The modifier-key events themselves just set a latch + return (previously a no-op for those codes). The BTN_LEFT branch is untouched. Vote: YES, strictly modifier-gated, BTN_LEFT + plain-key paths byte-identical.

## Scholar
Verify host-side via injected EV_KEY: present Alpha + Beta (Beta focused). Inject Super-down + Left + ups → the focused window (Beta) snaps left; read a left-half pixel = fill + a right-half pixel = bg → snap chord works. Inject Alt-down + Tab + ups → focus cycles Beta→Alpha; poll Alpha.focused==1 && Beta.focused==0 → cycle chord works. Assert snapok && cycleok. Then Super+Right on the now-focused Alpha for a screenshot of two windows tiled by keyboard. Vote: injected-chord readback (pixel + poll) + screenshot.

## Engineer
g_super_down / g_alt_down statics. wm_input EV_KEY additions (before the BTN_LEFT branch): `code==125 → g_super_down=value; return`; `code==56 → g_alt_down=value; return`; `value==1 && g_super_down && code∈{105,106,103,108} → efi_wm_snap(focus,1/2) / efi_wm_max(focus,1) / {snap0;max0}; return`; `value==1 && g_alt_down && code==15 → cycle g_wm_focus to next used window (raise+focus+composite); return`. efi_wm_snap/max are already forward-declared. wmkbd.c injects the chords via the INJECT ioctl 0x41570006 + verifies. Vote: two latches + four chord branches + one prog.

## Pathfinder
Keyboard tiling (Super+arrows) + Alt+Tab is THE power-user desktop interaction — every real OS has it. With mouse chrome + drag-snap + now keyboard chords, the WM has both interaction modalities a browser/Electron desktop user expects. Vote: ship it, marker wmkbd-17, screenshot the keyboard-tiled layout.

## Verdict — UNANIMOUS
Ship keyboard window-management chords (marker `wmkbd-17`): wm_input tracks g_super_down/g_alt_down (set only by KEY_LEFTMETA/LEFTALT) and, on a key-down while the modifier is held, dispatches Super+Left/Right→efi_wm_snap, Super+Up→efi_wm_max, Super+Down→restore, Alt+Tab→cycle focus. No new ioctl (composes existing verbs). Strictly modifier-gated → the plain-key probes (qwmkey/qwmkbsh) and the BTN_LEFT drag path are byte-behavior-identical. wmkbd.c injects the chords and verifies snap (pixel) + focus-cycle (poll) + a screenshot of two windows tiled by keyboard. Re-verify qwmkey/qwmkbsh/qwmrealdrag/qwmdrag/qwmclick/qwmsnap/qwmtiled + all wm probes. Revert to backup on any break.
