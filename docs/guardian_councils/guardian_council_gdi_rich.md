# Guardian Council — richer GDI + DIB blit (v2.31.0)

**Task:** Add the GDI primitives a browser needs — lines, ellipse, pixels, and
(critically) blitting an in-memory DIB into a window.

- **Architect:** Extend the existing per-window GDI command-list model; map each new
  call to a command type and replay via gfx (gfx_line/gfx_px/gfx_rect_round). The DIB
  needs a persistent per-window pixel buffer since render replays every frame.
- **Sentinel:** A DIB can be large — bound the dimensions (≤1024²), copy BGRX once into
  an efi_alloc'd buffer (64-bit path = interrupts on, safe). Handle biHeight sign
  (top-down vs bottom-up). The DIB blit is the single most browser-relevant primitive.
- **Scholar:** Windows 32bpp DIB pixels are BGRX = our col_t byte order, so the copy is
  direct. BITMAPINFOHEADER: biWidth@4, biHeight@8, biBitCount@14.
- **Engineer:** One program (winpaint_gui.c) exercises lines+ellipse+pixels+DIB in a
  real WM_PAINT (message loop). Verify the gradient image appears (proves the blit).
- **Pathfinder:** Present-a-pixel-buffer is how a browser paints. With GUI + GDI + DIB
  blit done, the next browser enabler is HTTPS/TLS (fetch) and the 32-bit WNDPROC.

**Verdict (5/5):** Add the GDI handlers + DIB store + render replay + winpaint_gui,
verify in QEMU. Ship v2.31.0 (prime).
