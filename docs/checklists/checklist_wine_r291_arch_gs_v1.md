# Checklist: wine r291 ARCH_SET_GS / call_init_thunk

- [x] Scan architecture-map.md
- [x] Guardian council convened
- [x] Backup `backups/linuxabi.c.v291.bak`
- [x] Patch linuxabi.c: ARCH_SET_GS (0x1001), ARCH_GET_FS (0x1003), ARCH_GET_GS (0x1004)
- [x] Sticky GS base re-apply after syscalls
- [x] Build BOOTX64.EFI
- [x] VBox test serial capture (r291 + r291b)
- [x] Serial: [R291-SET-GS], past RSP=0 #PF
- [x] r291b NOSUSP re-test
- [x] Update architecture-map.md + changelog.md
- [ ] set_event / user confirms working
- Residual wall: PEB.ProcessHeap=0 → unsafe_heap_from_handle; next r292
