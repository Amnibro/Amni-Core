# Checklist — user32 GUI window (sub-step a) v2.27.0

- [x] Back up efi_main.c, build_win.sh → backups/*.v2.26.0.bak
- [x] Study OS window system (gG.wins[], gfx_win_open, render_app, gfx_win_draw_all)
- [x] efi_main.c user32 layer: RegisterClassA/ExA (WNDCLASS @8/@64), CreateWindowExA/A
      (-> gfx_win_open + paint buffer + HWND), ShowWindow, UpdateWindow, DefWindowProcA,
      GetClientRect, DestroyWindow, PostQuitMessage, LoadCursor/Icon/StockObject, GetSystemMetrics
- [x] AMNI_APP_WIN32 (=32, outside dock range); render_app case (white client + title + markers,
      ready to blit paint buffer)
- [x] efi_win_resolve (GUI handlers -> fallback amni_win32_resolve); wire wine 64-bit path
- [x] build_win.sh: synth user32.lib + gdi32.lib, link all programs with them; build winhello_gui
- [x] programs/winhello_gui.c (RegisterClass + CreateWindowEx + ShowWindow + ExitProcess)
- [x] build_all stages winhello_gui.exe
- [x] build_efi/build_all OK; run_tests green (5399 + seg32 + 5 PE-run groups)
- [x] boot_smoke PASS
- [x] qwine wine winhello_gui.exe -> 6 imports, exit 0 (no crash)
- [x] qshot -> titled Win32 window visible on desktop + taskbar
- [x] changelog + architecture-map; version v2.27.0 (skipped 2.26 per creed)
- [x] refresh USB D:
- [ ] NEXT: GDI paint (BeginPaint/TextOutA/FillRect into paint buffer) then message loop + WNDPROC
