# checklist r309 no-clear-ldr v1

- [x] Scan architecture-map / changelog (r308b wall: 3 PE maps stick MZ/PE then #UD c000007b)
- [x] Root cause: post-MAP `lx_peb_clear_ldr()` empties PEB.Ldr between kernel32/kernelbase/ntdll maps
- [x] Guardian council majority: remove clear_ldr + TS0 after MAP; Initialized=0 on fake LDR
- [x] Backup `backups/linuxabi.c.v309.bak`
- [x] Apply `scripts/_r309_no_clear_ldr.py`
- [x] Rebuild EFI + amni_efi.img (BOOTX64 1734144)
- [x] QEMU serial: R309-NOCLR×3, no R306-TS0, 3 MAPOK MZ/PE — still #UD/c000007b; set_event=0
- [x] Update architecture-map.md + changelog.md
- [ ] User confirms working before claim done
- [ ] r310: apiset map_view MODLD-style fill (c0000482)
