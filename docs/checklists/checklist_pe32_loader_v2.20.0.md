# Checklist — PE32 / i386 loader v2.20.0

- [x] Back up loader_pe.c, test_pe_run.c, efi_main.c, build_win.sh, run_tests.sh → backups/*.v2.20.0.bak
- [x] Confirm toolchain builds a real PE32 (clang -target i386-windows, machine 0x14C)
- [x] Fix PE32 data-dir offsets: NUM_RVA32 92, DATA_DIR32 96 (were PE32+ 108/112)
- [x] amni_pe_load: accept PE32, add HIGHLOW (type 3) base relocations
- [x] amni_pe_resolve_imports: 32-bit IAT (4-byte thunks, 0x80000000 ordinal) keyed off !pe32p
- [x] Fix ternary inversion (pe32p == PE32-plus; 32-bit path is the else)
- [x] efi_main.c wine handler: detect !is_64bit → honest PE32 status, no fake exec
- [x] programs/win32hi.c + build_win.sh 32-bit build (kernel32_32.lib via dlltool -m i386 -k)
- [x] test_pe_run.c: PE32 load-only verification (machine 0x14C + imports>0)
- [x] build_all stages win32hi.exe; run_tests runs it (4th PE-run group)
- [x] Trace-verify exactly 3 real imports bound (ExitProcess/GetStdHandle/WriteFile)
- [x] run_tests green (5399 + 4 PE-run groups); 64-bit exec unaffected
- [x] boot_smoke PASS
- [x] qwine: wine win32hi.exe → i386 (PE32) status, honest pending note
- [x] changelog + architecture-map; version v2.20.0
- [x] refresh USB D:
