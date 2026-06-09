# v0.5.13 Checklist — Virtio Input + Handle Enumeration + Polling Loop

## Root Cause Analysis
- v0.5.12 debug confirmed: ABS:Y PTR:Y but get_state ALWAYS returns EFI_NOT_READY
- connect_all ran on 162 handles — USB driver binding attempted, but input still dead
- Theory: ConSplitter is the only AbsolutePointer instance; no real USB device handle exists
- EDK2 firmware bundled with QEMU Windows may lack UsbMouseAbsolutePointerDxe

## Changes

- [x] Backup to backups/v0.5.13/
- [x] Create this checklist
- [ ] efi.h: Type `handle_protocol` function pointer (currently void*)
- [ ] efi_main.c: Version bump 12 → 13
- [ ] efi_main.c: Add dbg_abs_hcnt, dbg_ptr_hcnt debug vars
- [ ] efi_main.c: Add to_b17() helper function for shorter debug code
- [ ] efi_main.c: Rewrite init_pointer — enumerate all handles via locate_handle_buffer(ByProtocol), try each via handle_protocol, prefer last real device
- [ ] efi_main.c: Rewrite init_abs_pointer — same handle enumeration approach
- [ ] efi_main.c: Replace wait_for_event main loop with polling (stall+check_event pump)
- [ ] efi_main.c: Update debug overlay — add ah= ph= handle counts to line 2
- [ ] run_vm.bat: Add -device virtio-tablet-pci alongside -usb -device usb-tablet
- [ ] Compile gfx.o + efi_main.o: 0 warnings
- [ ] Link BOOTX64.EFI
- [ ] Run 162 tests: all pass
- [ ] Deploy to efi_boot
- [ ] Update changelog.md
- [ ] Update architecture-map.md
