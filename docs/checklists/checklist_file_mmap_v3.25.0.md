# Checklist — v3.25.0 file-backed mmap (ANY-binary: toward ld.so)

- [x] Guardian council (5/5) + backups *.v3.25.0.bak (exec.h, efi_syscalls.c, linuxabi.c, build.sh, build_all.sh)
- [x] exec.h: amni_kernel_api_t += sys_mmap_fd(addr,len,prot,flags,fd,offset)
- [x] efi_syscalls.c: efi_sys_mmap_fd (anonymous -> efi_sys_mmap; file-backed fd>=0 + !MAP_ANONYMOUS -> alloc + memcpy g_files[fd].data+offset, clamped); api hook
- [x] linuxabi.c: case 9 -> sys_mmap_fd((void*)a0,a1,(int)a2,(int)a3,(int)a4,a5) (fallback sys_mmap)
- [x] programs/linuxmmap.c (raw-syscall): open staged mmaptest.txt -> mmap(NULL,4096,PROT_READ,MAP_PRIVATE,fd,0) -> compare first bytes to known string -> print PASS/FAIL
- [x] build_all.sh: stage mmaptest.txt (known content) + linuxmmap in staging list; programs/build.sh linuxmmap block
- [x] scripts/qmmap.ps1 (no net: linux linuxmmap, serial)
- [x] (attempt) obtain real ld-musl-x86_64.so.1 (Alpine apk correct URL / musl rootfs); if clean, stage at guest /lib/ + note; else SCOPE honestly in node_plan
- [x] build_all (clean, kernel size noted; linuxmmap + mmaptest.txt staged)
- [x] run_tests (>=5399 + host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (qmmap.ps1): file-backed mmap returns the file's bytes -> report HONESTLY; static ELFs (qdyn muslthread) still run
- [x] docs/node_plan.md dynamic-linking status (file-backed mmap done; MAP_FIXED + interp staging + dynamic-exec run scoped)
- [x] changelog + arch-map + memory + version bump 3.25.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
