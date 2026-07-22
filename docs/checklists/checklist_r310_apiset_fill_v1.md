# checklist r310/r310b apiset fill v1

- [x] Diagnose apiset c0000482: map_view anonymous empty (no MODLD)
- [x] Guardian path: fill mfs apisetschema into empty FIXED 64k high maps
- [x] Backup linuxabi.c.v310.bak
- [x] r310 first try too broad (pre-VFORK stall) → tighten r310b
- [x] Rebuild EFI + disk; QEMU prove R310b-APISET-FILL; load_apiset error gone
- [x] Update architecture-map + changelog
- [ ] User confirms done
- [ ] r311: residual #UD/c000007b after 3 PE maps → set_event
