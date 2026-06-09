# Checklist — v3.28.0 run a STOCK Alpine binary (busybox) + MAP_FIXED mmap

- [x] Guardian council (5/5) + backups *.v3.28.0.bak (efi_syscalls.c, efi_main.c, build_all.sh)
- [x] Obtain stock dynamic busybox (Alpine busybox-1.37.0-r14, ET_DYN, interp /lib/ld-musl, no extra .so) -> committed programs/rootfs/bin/busybox
- [x] efi_syscalls.c: efi_sys_mmap MAP_FIXED(0x10)+addr -> AllocateAddress(2) honor requested addr, zero, reuse-in-place fallback
- [x] efi_main.c: `linux` cmd path strip leading '/'/'.' + '/'->'\'  (so /bin/busybox resolves)
- [x] build_all.sh: stage programs/rootfs/bin/busybox -> guest /bin/busybox
- [x] build_all (clean, kernel size noted; busybox staged)
- [x] run_tests (>=5399 + host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (qbusybox.ps1): `linux /bin/busybox echo hello-from-amni` -> ran? output? exit? + ENOSYS radar gaps -> implement top 1-3 + re-run; report HONESTLY
- [x] Regression: dynhello (qdyn) still runs; static muslthread; file-mmap (qmmap)
- [x] docs/node_plan.md status (stock binary milestone; busybox radar gaps -> next)
- [x] changelog + arch-map + memory + version bump 3.28.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
