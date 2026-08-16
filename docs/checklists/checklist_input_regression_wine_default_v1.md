# Checklist: input regression (mouse/keyboard not registered) + wine default gate — v1 (2026-07-22)

Root cause hypothesis (from code map): `g_wine_test=1` default (efi_main.c:7284) runs `wine64 wineboot` synchronously at efi_main.c:7912 BEFORE the input/desktop loop at :7917; wine's current post-NLS #UD/SPAWN-KILL wall means the loop is reached late or in a wrecked state → no key/mouse polling. Input code itself untouched for 25+ commits.

- [x] 1. Backup src/kernel/efi_main.c → backups/efi_main.c.vr332.bak
- [x] 2. Set g_wine_test default 1 → 0 (efi_main.c:7284); wine rounds re-enable per-test as before
- [x] 3. Build (bash scripts/build_all.sh), EFI 1749504 bytes
- [x] 4. QEMU boot (fixed): FLIP/FRAME heartbeat live every 600 frames, zero WINE-TEST output
- [x] 5. QMP usb-kbd "hello123" → 8/8 WM_CHAR routed exactly (0x68 65 6C 6C 6F 31 32 33)
- [x] 6. QMP mouse rel-moves + right-click → cursor moved, desktop context menu opened (screendumps before/after)
- [x] 7. QEMU leak check: count 0 before and after ✔
- [x] 8. changelog.md + architecture_map.md r332 entries written
- [ ] 9. Resume wine wall (post-NLS #UD + SPAWN-KILL c000007b) with g_wine_test flipped on for test boots only
