# Checklist — Win11 centered taskbar (v2.8.0) — DONE

- [x] Add `gTH_center` (per-theme, set in `gfx_set_theme`; 1 for Win11)
- [x] Shared taskbar layout globals (`gTB_startX/startW/winX0/winSpace/winW`)
- [x] `gfx_taskbar` computes centered group layout + stores globals
- [x] `hit_start` reads `gTB_startX`/`gTB_startW` (extern)
- [x] Taskbar window-button hit reads `gTB_winX0`/`gTB_winSpace`/`gTB_winW`
- [x] Start menu opens above centered start button (clamped) when `gTH_center`
- [x] Start-menu click hit-test uses same centering formula
- [x] Build + injected-click verification: menu opened from a real click at centered position
- [x] `run_tests.sh` → 5,399 passed; `boot_smoke.ps1` → PASS
- [x] changelog (2.8.0) + backups + USB D: refresh (368128 bytes)
- [ ] Next: convert tray micro-labels to Segoe; themed app icons; saving-Notepad/file-mgr
