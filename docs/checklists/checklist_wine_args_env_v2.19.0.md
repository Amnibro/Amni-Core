# Checklist — wine args + env + Unicode v2.19.0

- [x] Back up win32_thunks.c, win32_thunks.h, efi_main.c, build_win.sh → backups/*.v2.19.0.bak
- [x] win32_thunks.c: settable cmdline (GetCommandLineA/W), env table
      (GetEnvironmentVariableA/W), CreateFileW (shared wf_open), WriteConsoleW,
      MultiByteToWideChar, WideCharToMultiByte, lstrcpyA/lstrcatA
- [x] Extend amni_win32_resolve with the new names
- [x] win32_thunks.h: declare amni_win32_set_cmdline
- [x] efi_main.c: split exe/args in `wine` handler, set real cmdline (+ autorun)
- [x] programs/winenv.c — reads cmdline + env + wide round-trip + WriteConsoleW
- [x] programs/build_win.sh — kernel32.def adds new exports, build winenv.exe
- [x] scripts/build_all.sh stages winenv.exe; run_tests.sh runs it through test_pe_run
- [x] build_efi/build_all OK; run_tests green (5399 + three PE-run groups)
- [x] boot_smoke PASS
- [x] qwine: `wine winenv.exe alpha beta 17` → cmdline/env/wide all correct, exit 0
- [x] changelog + architecture-map; version bump v2.19.0 (prime)
- [x] refresh USB D:
