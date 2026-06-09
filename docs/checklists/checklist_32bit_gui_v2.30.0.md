# Checklist — 32-bit GUI path (sub-step d) v2.30.0

- [x] Back up efi_main.c, seg32.c, build_win.sh → backups/*.v2.30.0.bak
- [x] pe32_call + dispatcher handle up to 12 args (pf12); args[16]; g_pe_* arrays -> 24
- [x] pe32_argbytes += user32/gdi32 stdcall byte-counts
- [x] pe32_tramp_resolver -> efi_win_resolve (32-bit GUI imports get trampolines)
- [x] Drop CreateWindowExA paintbuf alloc (firmware-free handlers in cli window)
- [x] g_win_is32 flag + bitness-aware RegisterClassA (WNDCLASS @4/@36 for 32-bit)
- [x] win32gui.c (PE32/i386, __stdcall, no msg loop: RegisterClass/CreateWindow/paint)
- [x] build_win.sh: 32-bit user32_32/gdi32_32 import libs; build win32gui
- [x] DEBUG: found 32-bit WNDCLASS offset crash -> bitness reader
- [x] DEBUG: found intermittent exit crash -> guest clobbers ebx/esi/ebp; moved orchestrator
      RSP + GDTR images to RIP-relative static memory (seg32.c)
- [x] build_efi/build_all OK; run_tests green (5399 + seg32 + 5 PE-run groups)
- [x] boot_smoke PASS; win32hi + 64-bit GUI regression OK
- [x] qwine wine win32gui.exe 6/6 stable, exit 0
- [x] qshot_serial: 32-bit GUI window with FillRect+TextOut+Rectangle visible
- [x] changelog + architecture-map; version v2.30.0
- [x] refresh USB D:
- [ ] NEXT: 32-bit WNDPROC callback (64->32 reverse transition); richer GDI/controls
