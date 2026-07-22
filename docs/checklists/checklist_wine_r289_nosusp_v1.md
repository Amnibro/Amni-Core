# checklist r289 — NOSUSP per-idx + VFORK break after init

- [x] Backup linuxabi.c.v289.bak
- [x] Per-idx last req (not reply fd — request/reply are different fds)
- [x] R289-NOSUSP zero suspend on 0x40 reply after req=4
- [x] R289-VFORK break after saw_initdone
- [x] Build BOOTX64.EFI with R289 strings
- [x] VBox test vbox_serial_r289.txt
- [x] Serial: R289-NOSUSP live; no PENDING; set_event no — post-init crash R289-NOSUSP, no select PENDING after init, set_event?
- [x] Docs
