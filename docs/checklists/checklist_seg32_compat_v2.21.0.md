# Checklist — 32-bit compatibility-mode execution v2.21.0

- [x] Back up efi_main.c, build_efi.sh, run_tests.sh → backups/*.v2.21.0.bak
- [x] seg32.h + seg32.c: GDT descriptor builder, 32-bit stub encoder, read CS/GDTR,
      live far-jmp compat-mode probe (cli/sti, GDT superset+restore, stack-free)
- [x] tests/test_seg32.c: assert-exact descriptor + stub byte encodings
- [x] Wire seg32 into build_efi.sh OBJS + run_tests.sh (build + run group)
- [x] efi_main.c: seg32probe command (env print + sub-4GB alloc + gated transition)
- [x] EFI builds (inline asm compiles clean)
- [x] build_all OK; run_tests green (5399 + test_seg32 + 4 PE-run groups)
- [x] boot_smoke PASS (probe is opt-in, not autorun)
- [x] qwine seg32probe → recovered sentinel 0x17C0DE17 => COMPAT-MODE EXECUTION VERIFIED
- [x] qshot screenshot captured
- [x] changelog + architecture-map; version v2.21.0
- [x] refresh USB D:
- [ ] NEXT: stdcall 32->64 trampolines into the 32-bit IAT + sub-4GB PE32 image load
