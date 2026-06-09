# Checklist — Keyboard double-input fix (v2.1.9) — COMPLETE

- [x] Backup: efi_main.c.v2.1.8.bak (pre-keyboard)
- [x] Diagnose: frame+source-tagged KEY log -> dup is 3 frames after original, from ConIn family (kb_poll delivers nothing in QEMU)
- [x] Tried + reverted source-specific dedups (kb_poll-echo, ConInEx-echo) — didn't catch ConIn-vs-ConIn double
- [x] FIX: source-agnostic dedup at dispatch — drop non-repeat key matching last accepted (scancode + case-folded char) within 4 frames
- [x] Excludes key-repeat (held keys) and single-source keyboards (no-op there)
- [x] Build EFI clean (442880 B)
- [x] Boot-test typing: `wine wincalc.exe` -> clean chars -> "Sum = 5050" PASS
- [x] Regression: `run hello.elf` typed -> file found + executed; "Hello" appears 2x (autorun+typed) => "ll" preserved; typed chars reconstruct to "run hello.elf"
- [x] boot_smoke PASS (filesystem mounted, autorun 4 ran, 0 panics)
- [x] Full suite 5399/0; focused tests all PASS
- [x] USB D: refreshed with the fix (boot file hash matches)
- [x] boot_exec_test.ps1 improved: types into the autorun-opened terminal (no F1 needed)
- [x] changelog v2.1.9 + architecture-map + version bump
- [ ] Real-HW validation wanted: confirm typing is clean on the maintainer's laptop (the only test that can confirm the heuristic timing)
