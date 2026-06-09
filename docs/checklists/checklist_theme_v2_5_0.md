# Checklist — Theme system + backgrounds (v2.5.0) — DONE

- [x] Gate on-screen debug overlay behind `gDbgOverlay` (default off, F12 toggles)
- [x] Theme engine in gfx.c: `gfx_set_theme(id)` + runtime color vars (accent/taskbar/title/body/border/taskfg)
- [x] Presets: 0 Amni, 1 Windows 11 (blue), 2 NixOS (catppuccin + mauve)
- [x] Route taskbar gradient/accent/start/window-buttons through theme
- [x] Route window title bar (+accent stripe), body, focus border through theme
- [x] `render_bg`: 5 background modes (waves/win11 bloom/nixos bloom/solid/starfield)
- [x] `gTH_custombg` flag so `gfx_desktop` skips wallpaper blit over render_bg
- [x] `theme amni|win11|nixos` + `background <0-4>` shell commands
- [x] Settings app theme switcher relabeled + applies theme/background on click
- [x] `scripts/qshot.ps1` (QMP screendump → PNG, optional shell-command drive)
- [x] Visual verification: Win11 blue bloom, NixOS mauve rice, overlay gone (screenshots)
- [x] `bash scripts/run_tests.sh` → 5,399 passed, 0 failed
- [x] `scripts/boot_smoke.ps1` → PASS
- [x] changelog (2.5.0) + backups + USB D: refresh (355328 bytes)
- [ ] Iteration 2 (next): Win11 centered/rounded taskbar + rounded window corners (needs hit-test rework), themed desktop icons, start-menu redesign
