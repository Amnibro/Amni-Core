# Checklist — Amni-Layer/Linux: REAL file WRITE for libc binaries v2.59.0

- [x] Guardian council (guardian_council_amni_layer_linux_filewrite.md) + backups (*.v2.59.0.bak)
- [x] efi_syscalls.c: fd table gains write-mode (writing/cap/wpath); efi_path_wide helper;
      efi_sys_open write-mode (O_WRONLY/O_RDWR/O_CREAT -> 64KiB buffer via efi_sys_mmap, stores wpath),
      read-mode unchanged; moved fd table + struct above efi_sys_write (visibility)
- [x] efi_sys_write: fd>=3 write-mode appends to the buffer (bounded by cap); fd 1/2 -> terminal+serial
- [x] efi_sys_close: write-mode flushes via amni_efi_file_write(wpath,data,size) then frees pages;
      read-mode frees via amni_efi_file_free
- [x] linuxabi.c: NO change needed -- openat passes flags to sys_open, write(fd>=3) already routes to
      sys_write, close to sys_close
- [x] programs/muslwrite.c (real libc open O_CREAT|O_WRONLY|O_TRUNC + write + close + reopen + read-back
      + verify) ; build.sh builds it via zig; build_all.sh stages it
- [x] test_linuxabi.c: openat passes O_WRONLY|O_CREAT|O_TRUNC (0x241) to sys_open; write(fd3) routes to
      sys_write -- now 25/25
- [x] host-verify test_linuxabi (25/25)
- [x] build_all OK (BOOTX64.EFI 567808 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux muslwrite amniout.txt` -> wrote 124 bytes, reopened + read back 124 bytes
      (content matches), round-trip OK real persistence, exit 0 (build/muslwrite.png)
- [x] changelog + architecture-map; engineering build v2.59.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + all fixtures + muslwrite)
- [ ] NEXT: more libc surface (getenv via envp, time, math) OR survey Node's needs (run a tiny probe,
      log first missing syscall: clone/futex/epoll/mmap PROT_EXEC) to map the big climb
