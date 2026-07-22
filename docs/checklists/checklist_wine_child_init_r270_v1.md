# Checklist r270 — VFORK child run + unique self-pid

- [x] Diagnose r269b: child load late; FDGRP tidx=01; no 2nd init_first
- [x] Backup linuxabi.c.v270.bak
- [x] g_lx_self_pid bump on top-level exec
- [x] VFORK-RUN child before return to parent
- [x] Prefer !started forkstyle in lx_run_one
- [x] Build BOOTX64.EFI
- [x] vbox_test r270
- [x] Analyze unix_pid unique + open_mapping + WINE64-TARGET
- [x] Update changelog/status
