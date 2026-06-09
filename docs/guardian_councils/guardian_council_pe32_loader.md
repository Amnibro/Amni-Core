# Guardian Council — PE32 / i386 loader (v2.20.0)

**Task:** Support 32-bit Windows binaries (PE32/i386) in the wine path.

- **Architect:** The 64-bit load path is mostly format-agnostic — add the 32-bit
  cases inside the existing functions (HIGHLOW reloc alongside DIR64; ptrsz-keyed
  IAT walk) rather than forking a parallel loader. No duplicate code.
- **Sentinel:** True i386 *execution* from long mode needs a compatibility-mode GDT
  segment + stdcall 32→64 trampolines — too deep + too crash-prone for one verified
  iteration. Land the LOADER, gate execution behind an honest status line. NEVER
  print a fake exit code for code that didn't run.
- **Scholar:** PE32 optional header differs from PE32+ (extra BaseOfData, 4-byte
  ImageBase) → DataDirectory is at 96, NumberOfRvaAndSizes at 92 (the code had the
  PE32+ 112/108 — dead until now). Fix the constants. `pe32p` == "PE32-plus" (64-bit),
  so 32-bit logic keys off `!pe32p` (a ternary inversion bit us first run).
- **Engineer:** Host-verify via `test_pe_run` (can't exec 32-bit in an x64 process —
  assert load+reloc+IAT: machine==0x14C, imports>0). Live QEMU shows the honest status.
- **Pathfinder:** This is half the Windows matrix; the next iteration's compat-mode
  segment + trampolines turns "loaded" into "runs."

**Verdict (5/5):** Extend `loader_pe.c` (PE32 parse-offset fix + HIGHLOW reloc + 32-bit
IAT), honest status in `efi_main.c`, new `win32hi.c`, verify host + QEMU. Ship v2.20.0.
