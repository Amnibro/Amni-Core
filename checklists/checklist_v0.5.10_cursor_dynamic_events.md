# v0.5.10 Checklist — Cursor Fix: Dynamic Events Array

## Root Cause
Events array includes NULL events when protocols not available, causing wait_for_event to fail. Wireless dongle not processed by QEMU usb-mouse.

## Changes

- [x] Backup files to backups/v0.5.10/
- [x] efi_main.c: Bump VER_PAT to 10
- [x] efi_main.c: Build events array dynamically: ftimer, then available input events (gAbs, c->ptr, gIn)
- [x] efi_main.c: wait_for_event with correct num_events, no NULL events
- [x] run_vm.bat: Change QEMU to usb-host for Razer dongle VID_1532 PID_009A
- [x] Build: 0 warnings, 162/162 tests
- [x] Update changelog.md
- [x] Update architecture map