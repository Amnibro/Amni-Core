# Guardian Council — GDI paint, sub-step b (v2.28.0)

**Task:** Make the Win32 window draw real GDI content (TextOutA/FillRect/Rectangle).

- **Architect:** Don't rasterize glyphs into a pixel buffer — record GDI calls into a
  per-window command list and replay through the OS gfx primitives (gfx_str_ui/
  gfx_fill/gfx_rect) at render time. Reuses the real font + fill engine.
- **Sentinel:** An HDC must identify its window (0x5000+idx) and GDI state (textcol)
  lives per-window. BeginPaint clears the list (a fresh paint); cap commands (32).
  Convert COLORREF (0x00BBGGRR) to col_t correctly.
- **Scholar:** PAINTSTRUCT.hdc@0, rcPaint@16; fill them so the app's BeginPaint
  contract holds. Stock brushes map id→color (WHITE/GRAY/BLACK…).
- **Engineer:** Verify visually — the window must show a filled rect, colored text,
  and an outlined rect, with correct colors. (gfx-dependent → QEMU-only.)
- **Pathfinder:** The app paints directly after ShowWindow for now; next the message
  loop moves painting into the WNDPROC (the real Win32 way) via WM_PAINT dispatch.

**Verdict (5/5):** Add the gdi32 command-list layer + render replay + winhello_gui
paint, verify in QEMU. Ship v2.28.0.
