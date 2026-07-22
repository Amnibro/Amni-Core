# Checklist r267 — fdtab always-switch + pump restore

- [x] Scan architecture-map / wine status
- [x] Root-cause: g_lx_spawned_wine stayed 0; main wine never fdtab_switch; PEER cgrp=cur=1
- [x] Backup efi_syscalls.c / linuxabi.c / efi_main.c → .v267.bak
- [x] Guardian council note
- [x] Broaden fdtab_switch gate to all g_wine_test syscalls
- [x] lx_run_one save/restore fdgrp around nested child
- [x] FORK-FROM-0 save before load(0)
- [x] q_cgrp shift on accept dequeue
- [x] CONNECT-GRP log + save client table after connect
- [x] accept restore prev_grp (success + early)
- [x] Set g_lx_spawned_wine on wine64/wine paths
- [x] Build BOOTX64.EFI
- [x] vbox_test → build/vbox_serial_r267.txt
- [x] Analyze PEER-SAME / CONNECT-GRP / open_mapping / epoll
- [x] Update changelog + wine_investigation_status + architecture-map
- [ ] User confirms working before claim complete
