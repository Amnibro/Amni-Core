# Checklist — stdcall 32→64 trampoline v2.22.0

- [x] Back up efi_main.c, seg32.c, test_seg32.c → backups/*.v2.22.0.bak
- [x] seg32.c: seg32_emit_tramp (caller/tramp/dispatcher + 4 far-pointers), tramp_handler,
      seg32_run_tramp_probe (gdt superset + emit + reuse seg32_probe)
- [x] seg32.h: declare new functions
- [x] test_seg32.c: assert-exact trampoline byte layout (rel32=0x52, far-pointers, opcodes)
- [x] efi_main.c: tramp32probe command (sub-4GB alloc + run + verify 0x1107)
- [x] FIX compat-mode RSP non-zero-extend: dispatcher mov esp,esp on entry
- [x] FIX orchestrator RSP save/restore across transition via rbx (seg32_probe)
- [x] build_efi OK; run_tests green (5399 + seg32 17 asserts + 4 PE-run groups)
- [x] boot_smoke PASS (probe opt-in)
- [x] qwine tramp32probe → result=0x1107 => STDCALL 32->64 TRAMPOLINE VERIFIED (2nd run after fixes)
- [x] qshot screenshot captured
- [x] changelog + architecture-map; version v2.22.0
- [x] refresh USB D:
- [ ] NEXT: per-import trampolines into the 32-bit IAT + sub-4GB PE32 image/stack + entry far-jmp -> run win32hi.exe
