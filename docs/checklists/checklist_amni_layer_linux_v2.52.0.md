# Checklist — Amni-Layer Linux personality toehold v2.52.0

- [x] Back up build.sh, build_efi.sh, efi_main.c, run_tests.sh -> backups/*.v2.52.0.bak
- [x] programs/linuxhello.c: raw `syscall` write(1,MSG)+exit(0), NO crt0; added to programs/build.sh
- [x] include/amni_core/linuxabi.h: decls
- [x] src/kernel/linuxabi.c: rdmsr/wrmsr; globals; amni_linux_dispatch (1=write,0=read,60/231=exit,
      12=brk,9=mmap,158=arch_prctl,default=-38 via gKernelApi); amni_linux_syscall0; module-asm
      amni_linux_syscall_entry (trap, marshal, dispatch, restore guest regs, jmp-back ring0);
      amni_linux_run (save/set/restore EFER/STAR/LSTAR/FMASK + SS/DS/ES, setjmp, Linux stack, jmp entry)
- [x] build_efi.sh OBJS += kernel/linuxabi
- [x] efi_main.c: include linuxabi.h; `linux <file>` command (load like run, amni_efi_syscalls_init,
      amni_linux_set_api(&gKernelApi), amni_linux_run)
- [x] build_all.sh: stage linuxhello into the boot programs dir
- [x] tests/test_linuxabi.c: dispatcher routing test (mock api); wired run_tests.sh
- [x] host-verify test_linuxabi (4/4)
- [x] build_all OK (BOOTX64.EFI 562688 bytes); run_tests green (5399 + linuxabi); boot_smoke PASS
- [x] VERIFIED LIVE: qshot_serial `linux linuxhello` -> "Hello from a REAL Linux ELF on Amni-Core"
      + [linux] exited code 0 + clean (no #GP after SS/DS/ES restore) in the NORMAL OS (build/linuxhello.png)
- [x] changelog + architecture-map (framed under Amni-Layer); version v2.52.0
- [x] refresh USB D: (BOOTX64 + linuxhello)
- [ ] NEXT: more Linux syscalls + fuller auxv (AT_PHDR/AT_RANDOM/...) -> a libc/busybox binary ->
      Node -> Claude Code -> telemetry (positive, onward)
