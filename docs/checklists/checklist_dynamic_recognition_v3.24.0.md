# Checklist — v3.24.0 dynamic-ELF recognition + ENOSYS syscall radar (ANY-binary rung 1)

- [x] Guardian council (5/5) + backups *.v3.24.0.bak (loader.h, loader_elf.c, linuxabi.c, efi_main.c, build.sh, build_all.sh)
- [x] loader.h: amni_loaded_binary_t += has_interp + interp[64]
- [x] loader_elf.c: amni_loader_parse_elf captures PT_INTERP path (p_offset/p_filesz -> interp[], has_interp=1)
- [x] linuxabi.c: ENOSYS recorder (default case records unknown nr, dedup, cap 24) + accessors amni_linux_enosys_count/get/reset
- [x] efi_main.c: `linux` cmd resets enosys before run; after exit prints "[linux] ENOSYS syscalls: a b c" (or none); if has_interp prints "[linux] dynamic ELF, interp=<path> (interpreter staging + ld.so run = next rung)"
- [x] programs/dynhello.c built `-dynamic` (ET_DYN) -> build.sh + build_all.sh staging
- [x] build_all (clean, kernel size noted; dynhello staged)
- [x] run_tests (>=5399 + host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (qdyn.ps1): static prog (qjs/muslthread) -> ENOSYS line shows clean/known set; `linux dynhello` -> recognized DYNAMIC + interp path printed -> report HONESTLY
- [x] docs/node_plan.md dynamic-linking status (recognition done; interp-load+staging+file-mmap+ld.so run scoped)
- [x] changelog + arch-map + memory + version bump 3.24.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
