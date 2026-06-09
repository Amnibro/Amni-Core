# Checklist — Win32 console breadth v2.25.0

- [x] Back up win32_thunks.c, build_win.sh → backups/*.v2.25.0.bak
- [x] win32_thunks.c kernel32: VirtualAlloc/VirtualFree, GetCurrentProcess/Thread/
      ProcessId/ThreadId, GetTickCount64, QueryPerformanceCounter/Frequency,
      GetSystemTimeAsFileTime, GetModuleFileNameA
- [x] win32_thunks.c CRT: vsnprintf/_vsnprintf, __acrt_iob_func, fwrite/fputs/fputc/
      fprintf/fopen/fclose/fread, strstr/strrchr/memchr/memcmp/strncat/atol/tolower/toupper
- [x] Extend amni_win32_resolve with all new names
- [x] build_win.sh: kernel32.def + msvcrt.def exports; build wincon2.exe
- [x] programs/wincon2.c — exercises snprintf/strstr/atol/VirtualAlloc/QPF/pid/fputs/fwrite
- [x] build_all stages wincon2.exe; run_tests runs it through test_pe_run (5th group)
- [x] host-verify wincon2 (all outputs correct, exit 0)
- [x] build_efi/build_all OK; run_tests green (5399 + seg32 + 5 PE-run groups)
- [x] boot_smoke PASS
- [x] qwine wine wincon2.exe → 12 imports, all APIs correct, exit 0
- [x] qshot screenshot captured
- [x] changelog + architecture-map; version v2.25.0
- [x] refresh USB D:
- [ ] NEXT: user32/gdi32 GUI layer (RegisterClass/CreateWindow/paint via gfx) + message loop
