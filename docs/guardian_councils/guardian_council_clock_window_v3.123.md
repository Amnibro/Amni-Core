# Guardian Council — v3.123.0: a live clock window (first app that does something over time, now VISIBLE)

Question: build clockwin — a process that presents a WM window and redraws the real wall-clock HH:MM:SS into it on a loop. And: why was no prior WM window ever visible in a screendump?

## Architect
The WM (g_wins/g_wbuf/wm_composite) drew to g_fb_base, which equals gG.fb == the GOP FRONT buffer (gfx.c:39 c->fb = gop->mode->fb_base). But the gfx desktop double-buffers: it renders to c->bb (back buffer) and gfx_flip blits bb->video every frame. So every desktop frame ERASED the WM's front-buffer drawing. Readback (clockwin reads /dev/fb0 = front buffer right after drawing) saw the window; a delayed screendump saw the desktop. Fix: composite the WM windows onto c->bb in the main render loop before gfx_flip. Vote: integrate via amni_wm_blit(bb) — clean, additive, no-op when no windows.

## Sentinel
Bootability is sacred. amni_wm_blit must be a strict no-op when no g_wins are used (boot/shell/node/forkexec present no windows -> unaffected). Keep wm_composite (front-buffer draw) UNCHANGED so clockwin's readback semantics stay identical -> all existing WM probes pass byte-for-byte. The only new behavior: windows that already exist become visible. Vote: SAFE if blit is draw-on-top (no full-screen clear) and gated on any-window.

## Scholar
Time source clock_gettime(228, CLOCK_REALTIME) is RTC-anchored (live, v3.103). nanosleep(35) is a NO-OP in our ABI -> cannot sleep with it; busy-wait on now() until the second changes (bounded by a 4e8 iter cap). The seconds-changed check (secf>sec0) proves LIVE ticking, not a static render. AMNI_WM_TEXT draws OVER pixels (no clear) -> add AMNI_WM_FILL (0x41570008) to clear the surface region each frame before redrawing the time. Vote: busy-wait + FILL-then-TEXT.

## Engineer
clockwin: open /dev/fb0, present a 160x50 surface, loop 3x {now()->HH:MM:SS, FILL clear, TEXT draw, busy-wait ~1s}, then readback white glyph pixels in the fb time region (>=15) + verify live, then HOLD the final frame ~5s (window persists; gives a stable screendump). Marker: clockwin-17 time=HH:MM:SS ticked. Vote: ship it.

## Pathfinder
This is the first "app that does something over time" AND the moment WM windows become actually visible on the desktop — a real step toward the GUI arc (browser/Electron/Steam windows). The compositor is still two layers (front wm_composite + bb-blit); a future rung unifies them (single compositor, per-process window ownership/cleanup). Vote: ship + note the unification as the next WM rung.

## Verdict
UNANIMOUS: build clockwin (busy-wait live clock + AMNI_WM_FILL surface clear) AND make WM windows visible by compositing g_wins onto the desktop back buffer (amni_wm_blit) before gfx_flip — additive, no-op when no windows, wm_composite unchanged so readback + all WM probes stay green. Verify: clockwin-17 + ticked + glyph readback + a real screenshot of the clock window; no regression across boot/node/WM/fork/TLS/claude + qreg.
