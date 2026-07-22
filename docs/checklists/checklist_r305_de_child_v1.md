# checklist r305 — #DE skip + multi-shot bulk → child init_first

- [x] Scan architecture-map (r303/r304 free-scan wall)
- [x] Backup efi_syscalls.c / efi_main.c → backups/*.v305.bak
- [x] Guardian council (majority: #DE handler + multi-shot bulk)
- [x] Install #DE ISR (vector 0) with Win64 RCX frame arg
- [x] multi-shot R305-BULK cursor (32×8GB per fault)
- [x] amni_de_install next to amni_ud_install (g_wine_test)
- [x] Rebuild BOOTX64.EFI + amni_efi.img
- [x] QEMU r305 ~300s IDE: prove markers
- [x] Update architecture-map + changelog
- [ ] User confirms working (do not claim full done)
- [ ] Next: R299-AMFS c0000141 / PE map image → set_event
