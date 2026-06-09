# v0.5.6 Checklist — Cursor Fix: Wait on Input Events

## Root Cause
v0.5.5 wait_for_event only waited on frame timer. Firmware only dispatches events that are being waited on. USB HCD input events were not in the wait list, so never signaled.

## Changes

- [x] Backup files to backups/v0.5.6/
- [x] efi_main.c: Bump VER_PAT to 6
- [x] efi_main.c: Create array of events: [ftimer, gAbs->wait_for_input, gIn->wait_for_key]
- [x] efi_main.c: In main loop, wait_for_event on the array, handle index: 0=timer→frame, 1=abs→poll_mouse, 2=key→poll_key
- [x] efi_main.c: Remove poll_mouse and key polling from busy loop, make event-driven
- [x] Build: 0 warnings, 162/162 tests
- [x] Update changelog.md
- [x] Update architecture map