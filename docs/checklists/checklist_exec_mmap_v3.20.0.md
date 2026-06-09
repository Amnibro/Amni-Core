# Checklist — v3.20.0 V8-JIT feasibility: executable mmap

- [x] Scan mmap path: linuxabi case 9 -> sys_mmap -> efi_sys_mmap (allocate_pages EfiLoaderData; ignores PROT). UEFI boot-services memory identity-mapped, no NX -> pages likely already executable.
- [x] programs/linuxjit.c (raw-syscall): mmap(4096, R|W|X, MAP_PRIVATE|ANON) via syscall 9 (6-arg sc6) -> write x86-64 'mov eax,17; ret' (B8 11 00 00 00 C3) -> cast to fn ptr -> call -> print result (expect 17)
- [x] programs/build.sh + scripts/build_all.sh staging for linuxjit
- [x] Guardian council (5/5) + backups *.v3.20.0.bak (build.sh, build_all.sh)
- [x] build_all (clean, kernel unchanged 667136; linuxjit built+staged)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE, scripts/qjit.ps1): `linux linuxjit` -> mmap -> 0x3DE40000, wrote 'mov eax,17; ret', CALLED it, returned 17 -> EXEC-FROM-MMAP WORKS (V8 JIT codegen feasible, NO --jitless needed; UEFI memory RWX as predicted). No kernel change required
- [x] update docs/node_plan.md rung 2 status (DONE)
- [x] changelog + arch-map + memory
- [x] version bump -> 3.20.0
- [x] refresh USB D:
- [x] commit + push origin/master
