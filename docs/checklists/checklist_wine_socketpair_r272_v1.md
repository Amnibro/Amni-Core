# Checklist r272 — WINESERVERSOCKET socketpair inherit

- [x] Diagnose r271 hang (child select on __wineboot_event)
- [x] Root: fdtab_fork zeroed all connected AF_UNIX → lost WINESERVERSOCKET
- [x] Root2: scm_send dropped fd 0/1/2 (not in g_files) → alloc_file_handle INVALID
- [x] Backup efi_syscalls.c.v272.bak
- [x] Patch FORK-KEEP-PAIR (socketpair peer-in-table)
- [x] Patch SCM-STDIO-MAT for fd 0/1/2
- [x] Build BOOTX64.EFI
- [x] vbox_test r272/f (socketpair + env copy + WSS inject)
- [x] Serial: child pid=0028 matches new_process; no select wineboot wait
- [x] Update changelog + wine_investigation_status
- [ ] r273: child past init_first → open_mapping → set_event → hellowin
