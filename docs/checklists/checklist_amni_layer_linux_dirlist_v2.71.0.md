# Checklist — Amni-Layer/Linux: directory listing (getdents64) v2.71.0

- [x] Guardian council + backups (*.v2.71.0.bak)
- [x] efi_syscalls.c: fd slot += isdir; efi_sys_open dir branch (amni_efi_file_list -> serialize
      linux_dirent64 into buffer); close frees dir buffer via free_pages; efi_sys_fsize dir -> -2;
      efi_path_wide drops trailing backslash for the dir itself
- [x] efi_file.c: amni_efi_file_read REJECTS directories (EFI_FILE_DIRECTORY attr) so open falls to
      the dir-list branch (was reading raw dir bytes as a file)
- [x] linuxabi.c: fstat(5) dir-aware (fsize==-2 -> S_IFDIR 0x4000); getdents64(217) -> sys_read;
      fcntl(72) -> 0
- [x] programs/musldir.c (real libc opendir/readdir); build.sh + build_all.sh build/stage via zig
- [x] test_linuxabi.c: fstat(dir)->S_IFDIR, getdents64(217)->sys_read routing -- now 31/31
- [x] host-verify test_linuxabi (31/31)
- [x] build_all OK (BOOTX64.EFI 569344 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux musldir .` -> listed 25 entries in \EFI\amni\programs\ (hello.elf ... muslcat
      ... winpaint_gui.exe) via opendir/readdir/getdents64, clean exit (build/musldir.png)
- [x] changelog + architecture-map; engineering build v2.71.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + all fixtures + musldir)
- [ ] NEXT: the big one -- real clone(56)+futex threads (Node thread pool); or stat-by-path / signals
