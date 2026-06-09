# Checklist — PE32 trampoline table v2.23.0

- [x] Back up efi_main.c, seg32.c → backups/*.v2.23.0.bak
- [x] efi_main.c: pe32_call (arity-aware), pe32_gateway_c (C dispatch), pe32_gateway (naked
      64-bit dispatcher), pe32_capture (memory-only), pe32_emit_demo (caller + per-import
      trampolines + IAT + handler table), pe32demo command
- [x] External linkage for asm-referenced globals (g_retfar2 etc. — only touched by asm)
- [x] FIX seg32_probe clobber list: add rcx/rdx/r8-r11 + xmm0-5 (delayed-crash bug)
- [x] capture-only writer (no ser_putc busy-wait in cli window)
- [x] build_efi OK; run_tests green (5399 + seg32 + 4 PE-run groups)
- [x] boot_smoke PASS
- [x] qwine pe32demo → 32-bit code prints via real WriteFile, ExitProcess 0, VERIFIED
- [x] scripts/qshot_serial.ps1 (serial-driven QMP screenshot) — screenshot captured
- [x] changelog + architecture-map; version v2.23.0 (prime)
- [x] refresh USB D:
- [ ] NEXT: load real win32hi.exe PE32 sub-4GB + point its IAT at trampolines + far-jmp entry
