# Checklist r268 — wineboot #UD / revert high-alloc spawn

- [x] Diagnose r267 #UD: wine at 0x18000000000 sp=1 vs r266c low efi_alloc
- [x] Backup efi_main.c / efi_syscalls.c .v268.bak
- [x] Revert spawn-on-wine64/wine (keep always fdtab from r267)
- [x] Widen #UD kill/reexec for high wine VA 0x18…
- [x] Build + vbox_test r268
- [x] Analyze PEER still 0 + past wineboot
- [x] Update changelog/status
