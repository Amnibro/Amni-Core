# v0.5.9 Checklist — Cursor Fix: Hardcode AbsolutePointer Mapping

## Root Cause
QEMU usb-tablet AbsolutePointer mode may have min_x/max_x not set correctly, or st.cur_x not updating. Wireless mouse input not processed.

## Changes

- [x] Backup files to backups/v0.5.9/
- [x] efi_main.c: Bump VER_PAT to 9
- [x] efi_main.c: Hardcode AbsolutePointer mapping assuming min=0, max=32767- [x] run_vm.bat: Change QEMU from usb-tablet to usb-mouse- [x] Build: 0 warnings, 162/162 tests
- [x] Update changelog.md
- [ ] Update architecture map