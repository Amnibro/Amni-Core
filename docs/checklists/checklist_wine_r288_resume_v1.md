# checklist r288 — resume after init_process_done / set_event

- [x] Scan architecture-map + r287b serial
- [x] Diagnose wall: VFORK-EXEC spin never exits; parent never resumes child suspend=1
- [x] Guardian council r288
- [x] Backup linuxabi.c.v288.bak
- [x] Patch: early VFORK return + NOSUSP force + wait4 spawn_exec
- [ ] Build BOOTX64.EFI
- [ ] VBox test → vbox_serial_r288.txt
- [ ] Serial: R288-VFORK, R288-NOSUSP, no select PENDING hang, set_event?
- [ ] Update architecture-map, changelog, wine_investigation_status
