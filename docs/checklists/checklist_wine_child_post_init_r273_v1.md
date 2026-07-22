# Checklist r273 — child hang after init_first

- [x] Scan architecture / wine status
- [x] Diagnose r272f: 002c init_first OK info_size=1334; no get_startup/open_mapping; only r4=40 then parent RLOOP fd=6
- [x] Compare r271: after init_first child continues open_mapping
- [x] Root suspects: writev EAGAIN corrupts total; PIPE_W no -EAGAIN; reply path POLLOUT
- [x] Backup linuxabi.c / efi_syscalls.c
- [x] Fix writev short-write/EAGAIN (mirror readv)
- [x] Fix FK_PIPE_W return -11 when full; blocking includes PIPE_W
- [x] Add [WVV] + [RPL-HDR] diagnostics
- [x] Guardian council
- [x] Build BOOTX64.EFI
- [x] vbox_test r273
- [x] Analyze serial (WVV, RPL-HDR, open_mapping, get_startup, set_event)
- [x] Update wine_investigation_status + changelog
- [ ] User confirms working
