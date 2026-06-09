# v0.5.8 Checklist — Cursor Fix: AbsolutePointer without check_event

## Root Cause
QEMU usb-tablet provides AbsolutePointer, but check_event may not be necessary or may be blocking. SimplePointer may not be available.

## Changes

- [x] Backup files to backups/v0.5.8/
- [x] efi_main.c: Bump VER_PAT to 8
- [x] efi_main.c: Uncomment gAbs block, remove check_event call for AbsolutePointer
- [x] efi_main.c: Keep SimplePointer as fallback
- [x] Build: 0 warnings, 162/162 tests
- [x] Update changelog.md
- [x] Update architecture map