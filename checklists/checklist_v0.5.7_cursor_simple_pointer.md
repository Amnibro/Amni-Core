# v0.5.7 Checklist — Cursor Fix: Force SimplePointer Fallback

## Root Cause
QEMU usb-tablet provides AbsolutePointer, but get_state may not update coordinates properly. Since gAbs is tried first and returns on success, SimplePointer fallback is blocked.

## Changes

- [x] Backup files to backups/v0.5.7/
- [x] efi_main.c: Bump VER_PAT to 7
- [x] efi_main.c: In poll_mouse, comment out gAbs block, force SimplePointer
- [x] Build: 0 warnings, 162/162 tests
- [x] Update changelog.md
- [x] Update architecture map