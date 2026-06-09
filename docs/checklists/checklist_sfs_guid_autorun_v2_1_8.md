# Checklist — SFS GUID fix + autorun (v2.1.8) — COMPLETE

- [x] Backups: efi_file.h.v2.1.7.bak, efi_main.c.v2.1.7.bak
- [x] FIX include/amni_core/efi_file.h: EFI_SFS_GUID 0x0964e5b2 -> 0x964e5b22 (was wrong -> FS never mounted)
- [x] efi_main.c: autorun_one (run/wine/mac exec, mirrors shell handlers) + autorun_boot (parse \EFI\amni\autorun.txt) + forward decl + call before main loop
- [x] build_all.sh: ship a 3-line demo autorun.txt (run/wine/mac one each)
- [x] boot_smoke.ps1: drop -machine q35 (use default like run_vm.bat); report filesystem mounted + autorun programs ran
- [x] scripts/boot_exec_test.ps1: keystroke-injection harness (kept; surfaced the GUI input findings)
- [x] Build EFI clean (443392 -> 442880 B after debug-log cleanup)
- [x] Boot-test: EFI SFS: OK; autorun reads file; ELF + PE + Mach-O ALL print their output on serial; 0 panics; PASS
- [x] Full suite still 5399/0; focused tests all PASS (GUID change is in EFI-only path, host tests unaffected)
- [x] changelog v2.1.8 + architecture-map + version bump + memory
- [ ] Observed-not-fixed: keyboard double-input (PS/2 + ConIn both deliver each key, case differs) and F-key scancode mapping (F1 -> 0x05) — needs real-keyboard investigation, do NOT change speculatively pre-deadline
- [ ] FUTURE: truncate-on-shrink in amni_efi_file_write
