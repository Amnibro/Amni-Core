# Checklist — v3.179.0: keyboard window-management chords

- [x] Scan: WM is mouse-driven; add KEYBOARD window management (Super+arrows snap/max/restore + Alt+Tab cycle) on the focused window
- [x] Guardian council (docs/guardian_councils/guardian_council_wmkbd_v3.179.md) — unanimous, strictly modifier-gated, plain-key probes byte-identical
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.179.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: g_super_down/g_alt_down latches (set ONLY by KEY_LEFTMETA 125 / KEY_LEFTALT 56); wm_input EV_KEY chord branches BEFORE the BTN_LEFT branch: value==1 && g_super_down && code in {105 L,106 R,103 Up,108 Down} -> efi_wm_snap(focus,1/2)/efi_wm_max(focus,1)/{snap0;max0}; value==1 && g_alt_down && code==15 Tab -> cycle g_wm_focus to next used window (raise+focus+composite). Each returns. BTN_LEFT branch UNTOUCHED
- [x] efi_syscalls.c: NO new ioctl (composes existing efi_wm_snap/efi_wm_max + focus cycle)
- [x] wmkbd.c: present Alpha+Beta (Beta focused); bg0=px(W*3/4,400); Super+Left (csuper 105) -> Beta snaps left, px(100,400)!=bg0 && px(W*3/4,400)==bg0; Alt+Tab (calt 15) -> focus Beta->Alpha, pfocus(Alpha)==1 && pfocus(Beta)==0; ok; marker wmkbd-17; Super+Right on Alpha for screenshot + PARK + build.sh + build_all.sh staging
- [x] qwmkbd.ps1 (serial, 56022) + qwmkbd_shot.ps1 (screenshot, 56024/56026)
- [x] Build clean: build_all.sh (BOOTX64.EFI 795136 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /wmkbd`: `wmkbd-17 keyboard-chords Super+Left-snaps-focused + Alt+Tab-cycles-focus` + RESULT True
- [x] SCREENSHOT delivered to the maintainer (build/wmkbd.png): Beta + Alpha tiled L/R PURELY by keyboard chords
- [x] NO regression: qwmkey + qwmkbsh (the touched key path -- real typing byte-identical) + qwmrealdrag + qwmdrag + qwmclick + qwmsnap + qwmtiled all True
- [x] full qreg ALL-REG-PASS + every probe True (node True/True; wrapper exit-1 = runner cleanup, content all green; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.178.0 -> 3.179.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = chords gated to Super/Alt-held + specific keycodes so plain typing untouched; client still solid fill when snapped/maxed) + pushed origin/master
- [x] memory file updated
