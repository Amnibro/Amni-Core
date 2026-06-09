# Checklist — richer GDI + DIB blit v2.31.0

- [x] Back up efi_main.c -> backups/efi_main.c.v2.31.0.bak
- [x] win32hwnd_t += curx,cury,pencol,dib,dibw,dibh; cmds[32]->cmds[48]
- [x] Handlers: MoveToEx/LineTo, Ellipse, SetPixel, RoundRect, CreatePen/SelectObject,
      SetDIBitsToDevice/StretchDIBits (win_dib_store: BITMAPINFOHEADER, top-down/bottom-up,
      copy BGRX into per-window efi_alloc buffer)
- [x] render_app replay cases 4=line(gfx_line),5=ellipse(scanline),6=setpixel(gfx_px),
      7=roundrect(gfx_rect_round),8=dibblit(gfx_px loop)
- [x] CreateWindowExA resets curx/cury/pencol/dib
- [x] gui_resolve += new names; gdi32.def += new names
- [x] winpaint_gui.c (64-bit, WM_PAINT: triangle lines, ellipse, pixel dots, gradient DIB blit)
- [x] build_efi/build_all OK; run_tests green (5399 + seg32 + 5 PE-run groups)
- [x] boot_smoke PASS; other GUI programs unaffected
- [x] qwine wine winpaint_gui.exe -> 21 imports, exit 0
- [x] qshot: triangle + ellipse + dots + DIB gradient visible in window
- [x] changelog + architecture-map; version v2.31.0 (prime)
- [x] refresh USB D:
- [ ] NEXT: 32-bit WNDPROC callback (64->32); HTTPS/TLS toward amni-browse
