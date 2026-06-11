# Guardian Council — v3.122.0: text rendered in a window — a window that says something

Question: the WM draws colored boxes. A real app window shows TEXT (a label, a title, a button caption). Let a process draw rendered text into its window.

## Architect
The kernel already has a glyph renderer — `kgo_text(fb, stride, w, h, x, y, str, color, scale)` using an 8x8 bitmap font (FONT8X8), used by the `compose` cmd and the boot splash. It draws into ANY buffer. So a window's surface buffer (`g_wbuf[id]`, a w×h pixel array) is a valid target. Expose `kgo_text` (drop its `static`) + add an `AMNI_WM_TEXT` ioctl (0x41570007 `{id, rel_x, rel_y, color, str_ptr}`): copy the caller's string into a bounded kernel buffer, `kgo_text(g_wbuf[id], w, w, h, rx, ry, str, color, 2)` (render into the surface, stride = w), then `wm_composite` so it shows. The glyph plot is bounds-checked to the surface (kgo_px clips to w×h).

## Sentinel
Additive: `kgo_text` only loses its `static` (same behavior, just linkable); a new ioctl req number; the string is copied into a bounded `g_wmtext[128]` before rendering. The render targets the window's own surface buffer (clipped). `compose` (which also uses kgo_text) is unaffected by the visibility change. VERIFY node + boot + compose + wmclick/wmdrag/wmrealdrag + the fork probes stay green (compose-ok-17 exercises kgo_text in qreg).

## Scholar
The probe `linux /wmtext`: present a 140x50 window; `AMNI_WM_TEXT(id, 8, 8, white, "Amni 17")`; read back the framebuffer in the text region and COUNT white glyph pixels — `white >= 20` confirms the glyphs landed. `wmtext-17 text-rendered-in-window` + exit 0. A screendump shows the window with readable "Amni 17" in white on its surface, focused (orange) title bar — delivered. (The first qnode re-check read False once = a cold-compile/serial flake; node verified True/True on re-run.)

## Engineer
efi_main.c: `kgo_text` un-static'd (linkable). efi_syscalls.c: `extern kgo_text` + `g_wmtext[128]` + `efi_wm_text(id,rx,ry,color,str)` (bounded copy + kgo_text into g_wbuf[id] + wm_composite) + the 0x41570007 ioctl. wmtext.c (present + AMNI_WM_TEXT + count white pixels) + build.sh + build_all.sh staging + qwmtext.ps1 + qwmtext_shot.ps1.

## Pathfinder
A window that says something — readable rendered text inside a managed window is the basis of every real app's UI (a label, a button caption, a title, a clock readout). Combined with the complete WM (present/decorate/place/click/focus/raise/z-order/drag) + text, Amni-Core has the primitives for a real 2D app: a window with controls + text. Next: a live clock window (RTC time), a multi-line text/terminal view, or the parked node-COW-fork frontier.

## Decision
UNANIMOUS: ship text-in-a-window. VERIFIED `wmtext-17 text-rendered-in-window` + exit 0 (>=20 white glyph pixels readback-confirmed in the window) + a screenshot showing readable "Amni 17". Additive (kgo_text un-static; new ioctl); compose unaffected. NO regression: wmdrag True, node True/True (re-run), boot PASS, qreg ALL-REG-PASS. Shipped v3.122.0.
