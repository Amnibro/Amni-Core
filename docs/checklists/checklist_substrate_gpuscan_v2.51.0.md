# Checklist — Substrate S5 gpuscan: locate the GPU on PCI v2.51.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.51.0.bak
- [x] ksubstrate.c: amni_pci_cfg_addr (0x80000000|bus<<16|dev<<11|fn<<8|reg&0xFC); amni_pci_bar_base
      (bar & ~0xF); amni_pci_bar_is_mem64 (bit0==0 && type==10) -- pure/host-testable
- [x] ksubstrate.h: decls
- [x] efi_main.c: outl/inl; ser_hex16/ser_hex32; pci_cfg_read via amni_pci_cfg_addr+outl/inl;
      `gpuscan` command: walk bus0..7/dev0..31/fn0..7, dump each device to serial, find class-0x03,
      compare BAR0 base to gG.fb -> term summary; READ-ONLY/reversible
- [x] test_ksubstrate.c: pci_cfg_addr (encode + reg align), bar_base, bar_is_mem64 tests
- [x] host-verify test_ksubstrate (35/35)
- [x] build_all OK (BOOTX64.EFI 560640 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal path unchanged; desktop GUI intact after gpuscan = reversible)
- [x] VERIFIED LIVE: qshot_serial `gpuscan` -> 6 PCI devices, display ctrl 0:2.0 1234:1111,
      BAR0=0x80000000 == GOP fb => GPU LOCATED + honest real-silicon note (build/gpuscan.png)
- [x] changelog + architecture-map; version v2.51.0
- [x] refresh USB D:
- [ ] NEXT: map GPU MMIO BAR + wire pm4.c into build_efi OBJS + `pm4test` (build a PM4 ring
      in-OS, dump NOP/CLEAR/DISPATCH dword stream to serial); then real-silicon boundary
