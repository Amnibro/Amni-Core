# Checklist — v3.175.0: title-bar buttons (min/max/close), mouse-driven

- [x] Scan: WM has all verbs but ioctl-driven; make them MOUSE-DRIVEN via title-bar chrome buttons (GUI push — browser/Electron window chrome)
- [x] Guardian council (docs/guardian_councils/guardian_council_wmbtn_v3.175.md) — unanimous, efi_wm_click-only, wm_input byte-unchanged
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.175.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: wm_draw_btns(fb,stride,W,H,i) — three 16x16 boxes at x+winw-(k+1)*20,y+4 (close/max/min) + dark glyph; called at end of wm_draw_one + wm_draw_one_to (additive)
- [x] efi_syscalls.c: efi_wm_click button scan BEFORE the window hit-test (after dock + taskbar branches): topmost window whose button box contains (sx,sy) -> efi_wm_close / efi_wm_max(toggle) / efi_wm_min + return. wm_input UNTOUCHED
- [x] wmbtn.c: present A; before=px(300,300)=bg; CLICK A max button -> maxed=px(300,300)!=bg; CLICK A close button (maximized coords) -> afterclose=px(300,300)==bg + CLOSE-ioctl cl==0; present B alone, shownB=client px, CLICK B min button -> hidB=bg; ok = maxok&&closeok&&minok; marker wmbtn-17; re-present windows for screenshot + PARK + build.sh + build_all.sh staging
- [x] qwmbtn.ps1 (serial) + qwmbtn_shot.ps1 (screenshot)
- [x] Build clean: build_all.sh (BOOTX64.EFI; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /wmbtn`: wmbtn-17 ... + RESULT True
- [x] SCREENSHOT delivered to the maintainer: windows wearing _ [] x title-bar chrome
- [x] NO regression: qwmclick + qwmdrag + qwmrealdrag (drag/focus byte-identical) + qdockmax + qwmmin all True
- [x] full qreg ALL-REG-PASS + suite 5399/0 (node True/True, ESP untouched during qreg)
- [x] CHANGELOG + arch-map updated
- [x] VERSION bump 3.174.0 -> 3.175.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor) + push origin/master
- [x] memory file updated
