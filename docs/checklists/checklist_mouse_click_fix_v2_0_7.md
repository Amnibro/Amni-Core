# Checklist — Mouse Click Fix v2.0.7

Task: Fix left/right click in VirtualBox + QEMU (real root cause: PS/2 zero-delta packet drop).

- [x] Scan architecture-map (Known Bug #1, marked "resolved v0.5.16" but still failing)
- [x] Convene guardian council (`guardian_council_mouse_click_fix_v2.0.7.md`) — Scholar's root-cause fix carries 4 votes
- [x] Backup original → `backups/efi_main.c.v2.0.6.bak` (252261 bytes)
- [x] Edit `ps2_poll` (`src/kernel/efi_main.c`): filter only on byte 0, require sync bit `0x08`, store dx/dy unconditionally
- [x] Compile `efi_main.o` with EFI flags (clang 22, `-target x86_64-unknown-windows`) — exit 0
- [x] Full EFI link → `build/BOOTX64.EFI` (424448 bytes) — clean (only pre-existing reffelt.c sign-compare warnings)
- [x] Update architecture-map Known Bug #1
- [x] Update changelog → v2.0.7
- [ ] **User verification:** boot VBox (`run_vbox.bat`) and QEMU (`run_vm.bat`), click without F9/F10. On QEMU `-serial stdio`, confirm `pkt=` increments and `ml=1`/`mr=1` on press. Report back.

Notes: position already worked (VMMDev / AbsolutePointer). This restores the *button* channel. F9/F10 retained as diagnostic fallback.
