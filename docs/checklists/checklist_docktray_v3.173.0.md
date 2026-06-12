# Checklist — v3.173.0: a live RTC clock in the dock tray (system tray)

- [x] Scan: dock (v3.171) + dock-click (v3.172) = usable taskbar; add a LIVE clock at the dock's right edge (a system tray) -- a ticking desktop element (GUI push, not fork padding)
- [x] Guardian council (docs/guardian_councils/guardian_council_docktray_v3.173.md) — unanimous, right-edge clock so the dock cells (dockclick math) are unshifted
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.173.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: wm_cmos(reg) [outb 0x70 / inb 0x71] + wm_rtc(h,m,s) [BCD->binary, honor the 24h/binary flag reg 0x0B bit 2, %24/%60]; wm_dock appends an HH:MM:SS kgo_text at x=W-110, y=dy+5 (light blue) AFTER the cells loop. The clock is at the RIGHT edge -> the dock cells (bx=8+n*128, left) are UNSHIFTED -> v3.172 dockclick cell-index math intact. Rendered in both compositor paths (wm_dock called from wm_composite + amni_wm_blit) -> live (redrawn every frame, RTC re-read each call)
- [x] docktray.c: present 1 window "Sys"; get W,H from ioctl 0x4600; sample barc=px(2,H-1) [dock bar, left of cells]; count clock-region pixels (y H-26..H-4, x W-120..W-4) != barc (traypx = glyph pixels); ok = id>=0 && traypx>=30; marker `docktray-17 live-clock-in-dock-tray traypx=NNNN`; PARK + build.sh + build_all.sh staging
- [x] qdocktray.ps1 (serial, port 55880) + qdocktray_shot.ps1 (screenshot, 55882/55884)
- [x] Build clean: build_all.sh (BOOTX64.EFI 791040 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /docktray`: `docktray-17 live-clock-in-dock-tray traypx=0440` + RESULT True (the HH:MM:SS clock glyphs render in the dock tray = 440 glyph pixels != the bar color)
- [x] SCREENSHOT delivered to the maintainer (build/docktray.png 1920x1440): the live RTC clock HH:MM:SS at the right of the dock + the "Sys" window cell on the left
- [x] NO regression (KERNEL/compositor change, additive; verify broad): qwmdock wmdock-17 + qdockclick dockclick-17 (cells unshifted) + qwmtask wm-task-17 + qdesktop all True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, clean -- ESP untouched during qreg)
- [x] CHANGELOG + arch-map updated
- [x] VERSION bump 3.172.0 -> 3.173.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = a live RTC clock/system-tray in the dock, redrawn each frame; right-edge so cells/dockclick math unshifted) + pushed origin/master
- [x] memory file updated
