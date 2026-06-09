# Checklist — v3.27.0 dynamic-exec: run a real dynamically-linked Linux binary via ld.so

- [x] Guardian council (5/5) + backups *.v3.27.0.bak (linuxabi.h, linuxabi.c, efi_main.c)
- [x] linuxabi.h: amni_linux_auxv_t += at_base
- [x] linuxabi.c: amni_linux_build_stack emits AT_BASE(7)=aux->at_base when nonzero; amni_linux_auxv_from_elf zeroes at_base
- [x] efi_main.c `linux` cmd: for has_interp -> build interp wide-path (/->\\, prefix \EFI\amni\programs\) -> amni_efi_file_read + amni_elf_load interp -> laux.at_base=interp load_base, jentry=interp entry, enter ld.so; else safe-refuse (do_run=0). Reuses idempotent R_X86_64_RELATIVE (no separate no-reloc path)
- [x] build_all (clean, kernel 674816 bytes)
- [x] run_tests (5399/0 + host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (qdyn.ps1): `linux dynhello` -> loaded interp at base -> entered ld.so -> 'dyn hello: 1+16=17' -> exit 0, ENOSYS none = REAL dynamic binary ran end-to-end via musl ld.so. Static muslthread still runs (g_val=153). HONEST.
- [x] docs/node_plan.md dynamic-linking status (dynamic-exec DONE; next = multi-.so staging + broaden syscalls -> stock Node)
- [x] changelog + arch-map + memory + version bump 3.27.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
