# Guardian Council — v3.139.0: a taskbar of minimized windows

Question: v3.138 minimize hides a window with no way to find or restore it. Add a taskbar that lists minimized windows by title — making minimize useful.

## Architect
A taskbar is a strip listing every minimized window as a labelled button. It belongs in BOTH compositors so it shows on the front buffer (for readback) and the desktop back buffer (for the screen): a wm_taskbar(fb,stride,W,H) that iterates g_wins, and for each used && hidden window draws a button (filled rect + the window's title via kgo_text). Called at the end of wm_composite and amni_wm_blit. Vote: a shared wm_taskbar drawn by both compositors.

## Sentinel
The taskbar is a no-op when nothing is minimized (the loop finds no hidden windows -> draws nothing), so every existing test (none minimize except wmmin) is unaffected -- the front/back buffers are identical to before. The taskbar sits at the top-left (y 8..30) clear of the cascaded windows (y 40+), so it never overlaps a window's surface readback. wmmin (which leaves a window minimized for its shot) does its marker readback BEFORE the final minimize and on window-region pixels, not the taskbar. Back up efi_syscalls.c (committed v3.138). Vote: SAFE if all WM probes stay green (they did).

## Scholar
Verify by taskbar pixels. Present a window, set its title "Min1". Read the taskbar region (y 8..30, x 8..96): before minimize it is empty (0 white -- desktop bg). Minimize the window. Read again: the taskbar now has the "Min1" glyphs (>=20 white). Assert before==0 && after>=20. The screenshot shows a gray button reading "Min1". Vote: taskbar white-glyph before/after.

## Engineer
wm_taskbar: n=0; for each used&&hidden window draw a button at (8+n*92, 8) 88x22, fill + kgo_text(title or "win") scale 2, n++. Add the call at the end of wm_composite (front, g_fb_*) and amni_wm_blit (back, dst). wmtask.c: present window, AMNI_WM_TITLE "Min1", barwhite() before, AMNI_WM_MIN(hide), barwhite() after, assert before==0 && after>=20 -> wmtask-17. Vote: ship.

## Pathfinder
A taskbar makes minimize a real workflow (hide, find it on the bar, restore) and is the seed of a dock / app switcher / window list — what a desktop with many windows needs. Next: click a taskbar button to restore (wire AMNI_WM_CLICK to the taskbar hit-test), a clock/tray, or a start menu. Vote: ship; click-to-restore is the natural follow-up.

## Verdict
UNANIMOUS: add wm_taskbar (a button per minimized window, by title) drawn by both compositors -- a no-op when nothing is minimized. Verify wmtask-17 (taskbar shows a minimized window's title, before/after readback) + a screenshot + NO regression across all WM probes + boot/node/fork/TLS/claude + qreg + suite.
