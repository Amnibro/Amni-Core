# Checklist — Amni-Layer/Linux: REAL file I/O + argv for libc binaries v2.58.0

- [x] Guardian council (guardian_council_amni_layer_linux_fileio.md) + backups (*.v2.58.0.bak)
- [x] exec.h: amni_kernel_api_t += sys_open/sys_close/sys_lseek/sys_fsize (appended, ABI-safe)
- [x] efi_syscalls.c: read-whole-file fd table (EFI_NFD=16) over amni_efi_file_read; sys_open
      (path under \EFI\amni\programs\), sys_read serves file fds, sys_close (frees), sys_lseek, sys_fsize
- [x] linuxabi.c dispatch: openat(257)/open(2) -> sys_open (was -2 stub), close(3) -> sys_close,
      lseek(8) -> sys_lseek, fstat(5) -> S_IFREG+st_size for files else S_IFCHR
- [x] linuxabi.c: amni_linux_run + build_stack take real argc/argv; build_stack lays argc/argv/envp;
      rsp 16-aligned dynamically (used slots)
- [x] efi_main.c `linux <file> [args...]`: tokenize into argv (largbuf/largv), path from argv[0],
      pass argc/argv to amni_linux_run
- [x] REAL FIX: muslcat #GP'd (err 0x40 = synthesized SS) because sys_open->amni_efi_file_read enters
      EFI firmware which re-enables interrupts -> timer ISR fires with bad SS. Fix: syscall entry handler
      loads a VALID SS (g_lx_ss = firmware SS) before calling the C dispatch/EFI -> no bad-SS fault
- [x] programs/muslcat.c (real libc open/read/write/close/printf) + programs/hello.txt (staged data)
- [x] build.sh builds muslcat via zig + stages hello.txt; build_all.sh stages muslcat + hello.txt
- [x] test_linuxabi.c: openat/read-file/fstat-file(S_IFREG+size)/lseek/close + build_stack(argc,argv)
      -- now 23/23
- [x] host-verify test_linuxabi (23/23)
- [x] build_all OK (BOOTX64.EFI 567296 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux muslcat hello.txt` -> argc=2 argv[1]=hello.txt, opened+read the real file
      (257 bytes), sum 1..17=153, clean exit 0 (build/muslcat.png)
- [x] changelog + architecture-map; engineering build v2.58.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + all fixtures + muslcat + hello.txt)
- [ ] NEXT: file WRITE (openat O_CREAT/write-back), more libc (math/getenv/time), multi-call program;
      then survey Node's big needs (clone/futex/epoll/mmap PROT_EXEC, dynamic loader)
