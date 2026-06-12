# Checklist — v3.176.0: window snap left/right half

- [x] Scan: WM is a real desktop (verbs + dock + chrome); add SNAP L/R half — the tiling verb a multi-window desktop expects
- [x] Guardian council (docs/guardian_councils/guardian_council_wmsnap_v3.176.md) — unanimous, additive, non-snapped byte-identical, efi_wm_max untouched
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.176.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: g_wins struct += snapped (existing fields unchanged); the client-draw in wm_draw_one + wm_draw_one_to -> (maxed||snapped) ? fill : g_wbuf [maxed=0 && snapped=0 BYTE-IDENTICAL]
- [x] efi_syscalls.c: efi_wm_snap(id,side) [1=left,2=right,0=restore] -- save geometry on entry from normal (reuse maximize's sx/sy/sw/sh/swinw/swinh; guard !snapped&&!maxed), set half-geometry (x, winw=W/2, winh=H-28, w=winw-2bw, h=winh-tb-bw), snapped=side, maxed=0; restore reverts; bump z + focus + composite. efi_wm_max NOT touched
- [x] efi_syscalls.c: gated ioctl 0x41570020 {id,side} -> efi_wm_snap (0x41570010=max, 0x41570020 free before COW probes at 0x41570011..1D)
- [x] wmsnap.c: present a window; bgL=px(100,400), bgR=px(W*3/4,400) [both desktop bg]; snap L (1) -> lL!=bgL && lR==bgR; snap R (2) -> rL==bgL && rR!=bgR; restore (0) -> px(100,400)==bgL; ok; marker wmsnap-17; then tile Left+Right for screenshot + PARK + build.sh + build_all.sh staging
- [x] qwmsnap.ps1 (serial, port 55992) + qwmsnap_shot.ps1 (screenshot, 55994/55996)
- [x] Build clean: build_all.sh (BOOTX64.EFI 794112 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /wmsnap`: `wmsnap-17 window-snap-left-right-half (snap-L+snap-R+restore ok)` + RESULT True
- [x] SCREENSHOT delivered to the maintainer (build/wmsnap.png): "Left" + "Right" windows tiled to the two halves, dock + clock visible
- [x] NO regression: qwmclick + qwmdrag + qwmrealdrag (drag/focus byte-identical) + qdockmax + qwmbtn + qwmmin + qwmresize all True
- [x] full qreg ALL-REG-PASS + every probe True (node True/True, clean -- ESP untouched during qreg; wrapper exit-1 is the runner cleanup, content all green)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.175.0 -> 3.176.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = snapped client is a solid fill, same surface cap as maximize) + pushed origin/master
- [x] memory file updated
