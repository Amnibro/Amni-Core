# Checklist — QEMU boot smoke-test + persistence verification (v2.1.7) — COMPLETE

- [x] Install QEMU (winget SoftwareFreedomConservancy.QEMU) — present at C:\Program Files\qemu\
- [x] scripts/boot_smoke.ps1 — headless OVMF boot of build/efi_boot, COM1 serial capture, timed kill, PASS/FAIL verdict
- [x] Fix: kill stale QEMU before run (pflash vars lock)
- [x] Fix: copy firmware to build\efi_code.fd (space in 'C:\Program Files\' broke Start-Process arg-splitting)
- [x] Fix: exclude reset/Resetting from panic detection (false positives)
- [x] VERIFIED boot: OVMF -> "Amni-Core GPU OS v0.6.6" splash -> all subsystems [##########] OK (RAM 505 MB) -> "Boot complete" -> GOP ok -> drivers connected (cn=160) -> stable main loop (F climbing), 0 panics. PASS, reproducible.
- [x] VERIFIED persistence: amni_efi_file_write = real UEFI SFSP (open READ|WRITE|CREATE -> write -> close); shell touch/write/rm/cp/mv/notepad-save all call it -> files persist on the USB FAT volume
- [x] No OS C code changed (harness + verification only) — build/tests unaffected
- [x] changelog v2.1.7 + architecture-map + version bump
- [ ] NEXT: keystroke-injected exec test (QEMU sendkey -> `run hello.elf`/`wine`/`mac` -> assert program output on serial)
- [ ] NEXT (low priority, needs boot-test): truncate-on-shrink in amni_efi_file_write (SetInfo or delete+recreate)
