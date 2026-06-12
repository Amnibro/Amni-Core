# Checklist — v3.177.0: drag-to-edge auto-snap (mouse-driven snap)

- [x] Scan: snap (v3.176) was ioctl-only; make it MOUSE-DRIVEN (Aero-Snap: drag title bar to screen edge -> auto-snap that half)
- [x] Guardian council (docs/guardian_councils/guardian_council_wmdragsnap_v3.177.md) — unanimous, small edge trigger, drag probes byte-identical
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.177.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: forward-decl efi_wm_snap (defined after wm_input); wm_input BTN_LEFT-RELEASE branch -> if dragging & pointer within 16px of L/R screen edge -> efi_wm_snap(drag_win, side) BEFORE clearing drag state. Grab branch UNTOUCHED; no edge -> byte-identical state-clear
- [x] efi_syscalls.c: NO new ioctl (composes the existing drag + the existing snap 0x41570020)
- [x] wmdragsnap.c: present a window; bg0=px(W*3/4,400); inject real evdev drag (pointer onto title bar, BTN down, pointer to x=5, BTN up) -> auto-snap left; lL=px(100,400)!=bg0 (fill proves SNAP not move) && lR=px(W*3/4,400)==bg0; ok; marker wmdragsnap-17; then drag a second window to the right edge for the screenshot + PARK + build.sh + build_all.sh staging
- [x] qwmdragsnap.ps1 (serial, 56002) + qwmdragsnap_shot.ps1 (screenshot, 56004/56006)
- [x] Build clean: build_all.sh (BOOTX64.EFI 794112 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /wmdragsnap`: `wmdragsnap-17 drag-title-to-screen-edge auto-snaps-left (mouse-driven snap)` + RESULT True
- [x] SCREENSHOT delivered to the maintainer (build/wmdragsnap.png): "Left" + "Right" windows tiled PURELY by drag-to-edge
- [x] NO regression: qwmrealdrag + qwmdrag (the touched drag path, byte-identical) + qwmclick + qwmsnap + qdockmax + qwmbtn all True
- [x] full qreg ALL-REG-PASS + every probe True (node True/True; wrapper exit-1 = runner cleanup, content all green; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.176.0 -> 3.177.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = snapped client is a solid fill, surface capped; edge trigger 16px) + pushed origin/master
- [x] memory file updated
