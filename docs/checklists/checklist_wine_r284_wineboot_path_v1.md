# checklist wine r284 wineboot path v1

- [x] Scan architecture-map / r283 wall (wineboot.exe NO_SUCH_FILE)
- [x] Guardian council r284
- [x] Backup linuxabi.c / efi_main.c / build_all.sh â†’ backups/*.v284.bak
- [x] Root: wine mfs child path never amni_lx_cache_real â†’ FAT wineboot invisible
- [x] linuxabi.c: child open/openat/stat/access try cache_real before mfo-miss
- [x] efi_main.c: preload /usr/lib/wine/x86_64-windows/wineboot.exe
- [x] build_all.sh + live stage wineprefix dosdevices/c:/windows/system32/wineboot.exe
- [x] Build BOOTX64.EFI
- [x] Rebuild image + vbox_test r284
- [x] Serial: create_file OK; no mfo-miss wineboot; set_event not yet (create_mapping wall)
- [x] Update changelog / architecture-map / wine_investigation_status
- [ ] User confirms working before claim complete

