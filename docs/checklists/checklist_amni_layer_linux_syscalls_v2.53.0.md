# Checklist — Amni-Layer Linux: broaden syscalls + auxv v2.53.0

- [x] Back up linuxabi.c/.h, build.sh, build_all.sh, test_linuxabi.c -> backups/*.v2.53.0.bak
- [x] linuxabi.c: rdmsr/wrmsr fwd-decl; broadened amni_linux_dispatch -- arch_prctl 158 SET_FS
      (g_lx_fsbase+g_lx_setfs), clock_gettime 228 (rdtsc->ts), getrandom 318 (xorshift),
      set_tid_address 218->1, set_robust_list 273->0, getuid/gid 102/104/107/108->0, getpid 39->1,
      ioctl 16->0, getcwd 79->"/", readlink 89->-22, openat 257->-2, close 3->0, lseek 8->0, munmap 11->0
- [x] amni_linux_syscall0: wrmsr IA32_FS_BASE if g_lx_setfs
- [x] amni_linux_run: save/restore IA32_FS_BASE; real auxv (AT_PAGESZ/AT_RANDOM->16 TSC bytes/AT_NULL),
      rsp 16-aligned (Linux process-entry convention)
- [x] linuxabi.h: amni_linux_last_fsbase()
- [x] programs/linuxhello2.c: exercises write+brk+arch_prctl+clock_gettime+getrandom, prints ALL OK;
      added to build.sh (-mstackrealign for C _start vs Linux entry alignment)
- [x] build_all.sh: stage linuxhello2
- [x] test_linuxabi.c: new route tests (arch_prctl/clock_gettime/getrandom/getuid/getpid)
- [x] host-verify test_linuxabi (10/10)
- [x] build_all OK (BOOTX64.EFI 564224 bytes); run_tests green (5399 + linuxabi); boot_smoke PASS
- [x] FIXED: movdqa #GP from rsp%16==0 (Linux) vs C-call %16==8 -> -mstackrealign on C fixtures
- [x] VERIFIED LIVE: `linux linuxhello2` -> brk+arch_prctl+clock_gettime+getrandom ALL OK + clean
      exit, no exception (build/linuxhello2.png)
- [x] changelog + architecture-map; version v2.53.0
- [x] refresh USB D: (BOOTX64 + linuxhello + linuxhello2)
- [ ] NEXT: full auxv (AT_PHDR/AT_PHENT/AT_PHNUM/AT_ENTRY from loaded image) -> attempt a static
      musl binary -> toward Node (positive, onward)
