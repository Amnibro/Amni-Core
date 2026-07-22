# checklist r302 child free-scan
- [x] Diagnose r301b: free-scan at 0x17fff… uses map_high (pool burn); ZP2M never fired; ends NEST-PF
- [x] Prefer zero_ro2m/zero_ro for high non-image not-present faults before map_from_boot/map_high
- [x] ZP2M batch 63→255
- [x] pipe_live: gen mismatch still live if data pending
- [x] epoll timeout=0 wine path: pump g_pump + re-scan
- [x] Backup efi_syscalls.c.v302.bak; rebuild
- [ ] QEMU stable: VFORK + R302-ZP2M + child init_first unix_pid=5 (flaky: r301b had VFORK; r302/r302c stalled pre-new_thread)
- [ ] R295-MAP / set_event
- [ ] User confirms
