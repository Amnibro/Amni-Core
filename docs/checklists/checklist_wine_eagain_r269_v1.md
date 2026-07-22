# Checklist r269 — EAGAIN/RLOOP fairness

- [x] Diagnose: after 0044 init_first, RLOOP fd=6 x1771 EAGAIN; no child open_mapping
- [x] Backup linuxabi.c.v269.bak
- [x] pump_threads runs full LX_NTH pass
- [x] RLOOP budget 20k + more pumps + pend snapshot log
- [x] epoll yields full RR before park
- [x] Build + vbox_test r269
- [x] Analyze open_mapping / EAGAIN / WINE64-TARGET
- [x] Update changelog/status
