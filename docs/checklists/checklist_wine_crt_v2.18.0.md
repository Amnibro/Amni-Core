# Checklist — wine CRT (msvcrt) v2.18.0

- [x] Back up win32_thunks.c, build_win.sh, run_tests.sh → backups/*.v2.18.0.bak
- [x] Add CRT to src/kernel/win32_thunks.c: one `crt_vsnfmt` core + printf, sprintf,
      snprintf, puts, putchar, malloc, calloc, realloc, free, memcpy, memset,
      memmove, strlen, strcmp, strncmp, strcpy, strncpy, strcat, strchr, atoi
- [x] Extend `amni_win32_resolve` with the CRT names (dll-agnostic chain)
- [x] programs/winmsvc.c — standard C: printf/sprintf/malloc/free/strlen/strcmp
- [x] programs/build_win.sh — synth msvcrt.lib, link every guest with both libs,
      build winmsvc.exe
- [x] scripts/build_all.sh — stage winmsvc.exe into EFI tree
- [x] scripts/run_tests.sh — also run winmsvc.exe through test_pe_run (host verify)
- [x] build_efi.sh + build_all.sh OK; run_tests stays green (>=5399 + new group)
- [x] boot_smoke PASS
- [x] qwine screenshot: `wine winmsvc.exe` prints formatted CRT output
- [x] changelog + architecture_map + in-OS version unchanged (no UI), bump to v2.18.0
- [x] refresh USB D:
