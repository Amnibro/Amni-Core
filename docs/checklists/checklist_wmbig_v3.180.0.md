# Checklist — v3.180.0: bigger window surfaces

- [x] Scan: windows capped at 160x120 (g_wbuf[8][WSURF_MAX]) -> can't show real content; raise the cap for a real viewport
- [x] Guardian council (docs/guardian_councils/guardian_council_wmbig_v3.180.md) — unanimous, byte-identical for small windows, .bss so binary unchanged
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.180.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: WSURF_MAX (160*120=19200) -> (320*240=76800); efi_wm_resize clamp w<=160/h<=110 -> w<=320/h<=240 (w*h<=WSURF_MAX still binds). All other g_wbuf accesses already bounded by WSURF_MAX -> unchanged for small windows
- [x] BSS/binary budget MEASURED: BOOTX64.EFI = 795136 bytes (IDENTICAL -- g_wbuf is .bss, not stored in the PE file; only the in-memory SizeOfImage reservation grows ~1.84MB) -> boot-confirmed (qwmsnap on the new kernel = True)
- [x] wmbig.c: present a 300x200 slate (0xFF2A3550) window, move to (60,80), title "Big Viewport", write 12 content lines; bg0=px(312,276) before; deep=px(312,276) after = client (250,170) si=51250 (>= old cap 19200, < new cap 76800); ok = deep==0xFF2A3550 && deep!=bg0 (proves the bigger surface renders past the old cap); marker wmbig-17; PARK + build.sh + build_all.sh staging
- [x] qwmbig.ps1 (serial, 56032) + qwmbig_shot.ps1 (screenshot, 56034/56036)
- [x] Build clean: build_all.sh + fetch_node.sh
- [x] VERIFIED `linux /wmbig`: `wmbig-17 big-window-surface 300x200-client-renders-deep-pixel ok` + RESULT True
- [x] SCREENSHOT delivered to the maintainer (build/wmbig.png): a genuinely bigger ~300x200 "Big Viewport" window with content (~3x the old window area), in the dock + clock
- [x] NO regression: qwmtext + qwmresize + qwmwrap + qwmcc + qwmtiled + qwmsnap + qwmkbd all True (byte-identical for existing small windows); qreg ALL-REG-PASS + node True/True
- [x] full qreg ALL-REG-PASS + every probe True (wrapper exit-1 = runner cleanup, content all green; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.179.0 -> 3.180.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = WM_TLINES text history still scrolls + snapped/maxed clients still a solid fill; the per-window SURFACE is genuinely big) + pushed origin/master
- [x] memory file updated
