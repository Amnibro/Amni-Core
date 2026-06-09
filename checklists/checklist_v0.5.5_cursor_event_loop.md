# v0.5.5 Checklist — Cursor Fix: Proper UEFI Event-Driven Main Loop

## Root Cause
UEFI `Stall()` is a busy-wait that does NOT lower TPL or dispatch pending timer events.
USB HCD polling runs on a periodic timer event — only dispatched when TPL drops via `WaitForEvent`.
Without `WaitForEvent`, the USB stack never polls QEMU's virtual usb-tablet → AbsolutePointer state never updates → cursor frozen.

## Changes

- [x] Backup files to backups/v0.5.5/
- [x] efi_main.c: Bump VER_PAT to 5
- [x] efi_main.c: Create periodic timer event (EVT_TIMER, 166000 = 16.6ms ≈ 60fps) before main loop
- [x] efi_main.c: Replace stall(1000) at end of loop with wait_for_event(timer) at top of loop
- [x] efi_main.c: Add stall(16000) fallback if create_event/set_timer fails
- [x] Build: 0 warnings, 162/162 tests
- [x] Update changelog.md
- [x] Update architecture map
