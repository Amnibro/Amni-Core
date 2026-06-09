# Checklist — GDI paint (sub-step b) v2.28.0

- [x] Back up efi_main.c → backups/efi_main.c.v2.28.0.bak
- [x] win32hwnd_t += gdicmd_t cmds[32], ncmd, textcol (per-window GDI command list)
- [x] gdi32 handlers: BeginPaint/EndPaint (PAINTSTRUCT), GetDC/ReleaseDC, TextOutA,
      FillRect, Rectangle, SetTextColor, SetBkMode, GetStockObject (brushes), InvalidateRect
- [x] HDC maps to window (0x5000+idx); GDI calls record commands; render_app replays
      via gfx_str_ui/gfx_fill/gfx_rect (COLORREF -> col_t)
- [x] gui_resolve += gdi32 names
- [x] winhello_gui.c: BeginPaint + FillRect + TextOutA(x2) + Rectangle + EndPaint
- [x] build_efi/build_all OK; run_tests green (5399 + seg32 + 5 PE-run groups)
- [x] boot_smoke PASS
- [x] qshot: window shows FillRect + colored TextOutA + Rectangle outline (13 imports, exit 0)
- [x] changelog + architecture-map; version v2.28.0
- [x] refresh USB D:
- [ ] NEXT: cooperative message loop (GetMessage/DispatchMessage -> WNDPROC WM_PAINT/WM_DESTROY)
