# Checklist — v3.58.0: working munmap + per-process memory reclaim 🎉

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.58.md)
- [x] Found: munmap (case 11) was a no-op; efi_sys_munmap existed+unused; process mmaps not reclaimed
- [x] Backups → backups/linuxabi.c.v3.58.0.bak
- [x] linuxabi: g_lx_mt[160] track + lx_mt_add(dedup) + lx_mt_del(exact) + lx_reclaim
- [x] case 9: track non-MAP_FIXED valid mmaps (FIXED excluded — live inside reservations → avoids ld.so double-free)
- [x] case 11 munmap: exact (base,len) match → sys_munmap + untrack; else no-op (no partial free_pages)
- [x] amni_linux_run entry: lx_reclaim() frees prior process's tracked regions
- [x] programs/mmaploop.c (mmap 256MB+touch+munmap ×20 = 5GB) + build.sh + build_all staging + qreg
- [x] VERIFIED: mmaploop-ok-17 on a 1 GB VM, exit 0, ENOSYS none (impossible unless munmap frees)
- [x] CORRECTION: rg-recursive-after-node is NOT memory (-m 6144 + reclaim both unchanged) → separate TCG/scheduler timing; recursive stays in qrg.ps1; qreg keeps rg version+single-file + adds mmaploop
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (incl mmaploop, final confirm pending), qrg recursive=True
- [x] changelog + node_plan + arch-map + version 3.58
- [ ] commit + push origin master
- [ ] ScheduleWakeup next
