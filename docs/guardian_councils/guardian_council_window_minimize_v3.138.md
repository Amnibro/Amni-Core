# Guardian Council — v3.138.0: window minimize/restore

Question: add minimize/restore — hide a window without closing it, then bring it back — completing the window-chrome verb set.

## Architect
A minimized window is just a window that isn't drawn but still exists (unlike close, which frees the slot). Add a `hidden` flag to g_wins; both compositors (wm_composite via wm_draw_one for the front buffer, amni_wm_blit via wm_draw_one_to for the desktop back buffer) skip a hidden window — exactly like used=0, but reversible. AMNI_WM_MIN(id, state) toggles it + recomposites. Vote: a hidden flag + a min ioctl.

## Sentinel
wm_draw_one / wm_draw_one_to render EVERY window — the skip must be guarded so non-hidden windows are unaffected. efi_wm_present resets hidden=0 (a fresh window is visible). On hide, drop focus if focused; on restore, raise (z=g_wz++) so it comes to front. Re-verify every WM probe (close/own/drag/text/clock/two/ansi/etc.). Back up efi_syscalls.c (committed v3.137). Vote: SAFE if all WM probes stay green (they did).

## Scholar
Verify the full reversible cycle by pixels. Present A (green) + B (red), move B clear of A. Read B's surface (red) and A's (green). Minimize B -> read B's region (no longer red -> the window is gone) and A (still green). Restore B -> read B's region (red again) and A (still green). Assert all four transitions. The screenshot (B left minimized) shows only A, with the desktop where B was. Vote: 4-point before/min/restore pixel check.

## Engineer
g_wins[].hidden; efi_wm_min(id,state){ hidden=state; state?drop-focus:raise-z; wm_composite } + ioctl 0x4157000E {id, state}; wm_draw_one/_to early-return if hidden; present resets hidden. wmmin.c: present A+B, move B, snapshot, minimize B, snapshot, restore B, snapshot, assert -> wmmin-17 (then minimize B again so the screenshot shows it hidden). Vote: ship.

## Pathfinder
Minimize is the last common window-chrome verb (present/move/close/resize/title/minimize all done now) — what a taskbar, an app switcher, and a windowed browser/Steam need. Next: a taskbar/dock of minimized windows, an app switcher, or focus-by-click cycling. Vote: ship; the verb set is complete.

## Verdict
UNANIMOUS: add AMNI_WM_MIN (0x4157000E {id, state}) + a g_wins[].hidden flag that both compositors skip (reversible, present resets it). Verify wmmin-17 (minimize then restore, 4-point pixel readback) + a screenshot + NO regression across all WM probes + boot/node/fork/TLS/claude + qreg + suite.
