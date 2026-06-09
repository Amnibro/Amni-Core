# Checklist — Amni-Layer/Linux: full auxv + musl-startup syscalls v2.54.0

- [x] Back up linuxabi.h/.c, efi_main.c, programs/build.sh, build_all.sh, test_linuxabi.c -> backups/*.v2.54.0.bak
- [x] linuxabi.h: add amni_linux_auxv_t{phdr,phent,phnum,entry}; amni_linux_run(+aux); decls
      amni_linux_build_stack, amni_linux_auxv_from_elf
- [x] linuxabi.c: pure amni_linux_auxv_from_elf (read e_phoff 0x20 / e_phentsize 0x36 / e_phnum 0x38)
- [x] linuxabi.c: pure amni_linux_build_stack (20-slot: argc/argv0/null/null + auxv PHDR/PHENT/PHNUM/
      PAGESZ/ENTRY/RANDOM/EXECFN/NULL)
- [x] linuxabi.c dispatch: 63 uname (fill utsname Linux/amni-core/5.15.0-amni/x86_64), 202 futex->0,
      302 prlimit64->0 (+fill old_limit), 99 sysinfo->0 (zero struct)  [334 rseq already -> -38]
- [x] linuxabi.c: amni_linux_run takes const amni_linux_auxv_t*; uses build_stack; rsp 16-aligned (160B)
- [x] efi_main.c `linux` cmd: amni_linux_auxv_from_elf(ld, limg.load_base, limg.entry_addr,&aux);
      pass &aux to amni_linux_run
- [x] programs/linuxauxv.c: crt0-style _start (capture rsp) -> lstart parses argc/argv/envp/auxv,
      verifies AT_PAGESZ/PHENT/PHNUM/PHDR/ENTRY/RANDOM, calls uname + futex, prints ALL OK
- [x] programs/build.sh + scripts/build_all.sh: build + stage linuxauxv
- [x] test_linuxabi.c: new tests (auxv_from_elf offsets, build_stack layout, uname fields, futex,
      prlimit64, sysinfo) -- prior 10 kept green
- [x] host-verify test_linuxabi (15/15)
- [x] build_all OK (BOOTX64.EFI 564736 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] REAL FIX: guests #GP'd (err 0x40 = synthesized SS) on a mid-guest firmware timer ISR ->
      cli/sti around the cooperative guest in amni_linux_run (per-syscall kstack prototyped + reverted)
- [x] FIXED fixture clang -O2 ternary hex codegen quirk -> branchless lookup table
- [x] VERIFY LIVE: `linux linuxauxv` -> AT_ENTRY matches loader, AUXV + uname + futex ALL OK,
      clean exit (build/linuxauxv.png)
- [x] changelog + architecture-map; engineering build v2.54.0 (on-screen OS stays v0.17.0)
- [x] refresh USB D: (BOOTX64 + linuxhello + linuxhello2 + linuxauxv)
- [ ] NEXT: obtain a musl toolchain -> run a REAL static-musl hello (we're ready); onward to Node
