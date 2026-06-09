# Checklist — Win32 message loop (sub-step c) v2.29.0

- [x] Back up efi_main.c → backups/efi_main.c.v2.29.0.bak
- [x] Message queue (winmsg_t g_msgq[32] head/tail) hoisted before first use
- [x] GetMessageA (pop, return 0 on WM_QUIT), PeekMessageA, TranslateMessage,
      DispatchMessageA (calls guest WNDPROC via fn ptr: WndProc(hwnd,msg,wp,lp))
- [x] PostQuitMessage queues WM_QUIT; ShowWindow seeds WM_PAINT+WM_DESTROY;
      CreateWindowExA resets queue
- [x] CreateSolidBrush/DeleteObject; stock_color handles 0x7C000000|colorref
- [x] gui_resolve += message + brush names; gdi32.def += CreateSolidBrush/DeleteObject
- [x] winmsg_gui.c: real RegisterClass/CreateWindow/message loop + WndProc (WM_PAINT paint, WM_DESTROY PostQuit)
- [x] build_efi/build_all OK; run_tests green (5399 + seg32 + 5 PE-run groups)
- [x] boot_smoke PASS
- [x] qwine wine winmsg_gui.exe -> 17 imports, EXITS cleanly (loop terminated, no hang)
- [x] qshot: window shows WndProc-painted content (FillRect+TextOutA+Rectangle)
- [x] changelog + architecture-map; version v2.29.0 (prime)
- [x] refresh USB D:
- [ ] NEXT: 32-bit GUI path (efi_win_resolve into pe32_tramp_resolver + user32/gdi32 argbytes)
