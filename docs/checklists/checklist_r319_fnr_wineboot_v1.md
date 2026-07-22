# checklist r319 FNR high wineboot preferred v1

- [x] Diagnose wineboot 0x140000000 OOM: MAP_FIXED_NOREPLACE (0x100022) weak path
- [x] Backup efi_syscalls.c.v319.bak
- [x] R319-FNR-HI/POOL for va>=4GB NOREPLACE (+ map_phys_force)
- [x] Rebuild EFI 1741312
- [ ] VBox retest (host: VERR_UNRESOLVED_ERROR)
- [ ] QEMU retest (host: pagefile/jit OOM)
- [ ] Prove R319-FNR on 0x140000000; no IMAGE_NOT_AT_BASE wineboot
- [ ] Past post-NLS c000007b; set_event
- [ ] User confirms done
