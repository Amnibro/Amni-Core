# Checklist — v3.72.0: shared memory (memfd_create + shared mmap) 🎉

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.72.md)
- [x] Backups → backups/{linuxabi.c,efi_syscalls.c}.v3.72.0.bak
- [x] FK_MEMFD fd kind
- [x] efi_sys_memfd_create(name,flags)→fd; efi_sys_ftruncate(fd,len)→alloc/grow backing+size (FK_MEMFD; else 0)
- [x] mmap_fd: FK_MEMFD top branch → return shared backing (data+offset), no fresh alloc/copy
- [x] close: explicit FK_MEMFD no-free branch (reclaim frees the tracked mapping; never free_pool a free_pages region)
- [x] api wiring (exec.h decls) + linuxabi cases 319 (memfd_create) + 77 (ftruncate)
- [x] programs/shmtest.c (memfd→ftruncate(4096)→mmap A write pattern→mmap B sees it→shmtest-ok-17) + build.sh + build_all staging
- [x] VERIFIED standalone: shmtest-ok-17, exit 0, ENOSYS none
- [x] Added shmtest to qreg
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (final confirm pending), qrg recursive (unaffected)
- [x] changelog + node_plan + arch-map + version 3.72
- [ ] commit + push origin master
- [ ] ScheduleWakeup v3.73 (rung 4: in-process first-window demo — shm surface → minimal compositor → GOP framebuffer)
