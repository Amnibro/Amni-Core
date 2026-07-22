# checklist r290 — initpark + wakesel (proper wait_suspend path)

- [x] Backup linuxabi.c.v290.bak
- [x] Remove NOSUSP zero (caused RSP=0 crash via skip wait_suspend)
- [x] R290-INITPARK: park after init_process_done reply so parent can resume
- [x] R290-WAKESEL: force select PENDING→0 after initdone (backup)
- [x] Build EFI with R290 markers
- [x] VBox test
- [x] Serial: INITPARK+WAKESEL+TEB ok; set_event no; PE crash INITPARK, WAKESEL?, resume, set_event?
- [x] Docs
