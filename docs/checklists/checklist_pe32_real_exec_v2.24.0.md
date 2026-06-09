# Checklist — real PE32 execution (win32hi.exe) v2.24.0

- [x] Back up efi_main.c → backups/efi_main.c.v2.24.0.bak
- [x] efi_alloc_low (AllocateMaxAddress sub-4GB allocator)
- [x] pe_streq + pe32_argbytes (stdcall arg-bytes per kernel32 func)
- [x] pe32_tramp_resolver (per-import: resolve handler + build trampoline + IAT slot = stub addr)
- [x] pe32_execute (sub-4GB load + gdt superset + resolve via tramps + launch stub + seg32_probe + free)
- [x] Wire wine PE32 branch -> pe32_execute (replace "execution pending" status)
- [x] build_efi OK; run_tests green (5399 + seg32 + 4 PE-run groups)
- [x] boot_smoke PASS; 64-bit wine unaffected (hellowin autoruns)
- [x] qwine `wine win32hi.exe` -> "Hello from a real 32-bit (i386/PE32) Windows .exe on Amni-Core!" exit 0
- [x] qshot_serial screenshot captured
- [x] changelog + architecture-map; version v2.24.0
- [x] refresh USB D:
- [ ] NEXT: user32/gdi32 -> gfx + fiber message loop -> real Win32 GUI window
