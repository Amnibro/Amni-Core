# Guardian Council r284 — wineboot path / mfo-miss

## Problem
r283c: child reaches get_startup_info then `create_file` for `C:\windows\system32\wineboot.exe` → `NO_SUCH_FILE` / exit `0xC0000135`. Serial: `mfo-miss /usr/lib/wine/x86_64-windows/wineboot.exe` even though file is staged under `EFI/amni/programs/usr/lib/wine/x86_64-windows/`.

## Guardians

### Architect
Wine PE search needs both (1) dll dir open of `x86_64-windows/wineboot.exe` and (2) optional dosdevices C: layout. Root is memfs, not missing host file.

### Sentinel
`mfs_syscall` for wine always passes `child||g_lx_spawned_wine` true. Child open branch never calls `amni_lx_cache_real`. FAT files only visible if preloaded.

### Scholar
Preload wineboot alone is not enough long-term (wineboot loads many PE DLLs). Enable on-demand cache_real for wine open/stat/access.

### Engineer
Ship: (A) child open/openat/stat/fstatat/access → cache_real when not virt and not O_CREAT; (B) preload wineboot.exe; (C) stage prefix `dosdevices/c:/windows/system32/wineboot.exe` + `drive_c` copy for path hygiene.

### Pathfinder
After create_file succeeds, watch for PE import cascade, registry create_key, set_event, then hellowin REEXEC.

## Vote
Majority: Engineer path (A+B+C). 5/5 agree cache_real for child is required; staging/preload are belt-and-suspenders.

## Decision
Implement A+B+C as r284. Test via vbox serial for `WS-CACHE`/`wcr` wineboot, create_file status 0, absence of `0xC0000135` on wineboot open.
