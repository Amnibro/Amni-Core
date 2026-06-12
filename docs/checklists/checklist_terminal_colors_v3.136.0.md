# Checklist — v3.136.0: terminal colors (per-line color in the console)

- [x] Scan: wm_render took a single fg + redrew ALL lines with it -> per-line color lost; PUTS/WRITE fg param already exists
- [x] Guardian council (docs/guardian_councils/guardian_council_terminal_colors_v3.136.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.136.bak from committed v3.135)
- [x] efi_syscalls.c: g_wtcol[WM_MAXW][WM_TLINES]; wm_pushline1(id,s,n,col) stores g_wtcol[id][ln]=col + shifts it on scroll; wm_pushline threads col; wm_render(id,bg) draws each line in g_wtcol[id][i] + cursor in the last line's color; efi_wm_puts/efi_wm_write pass fg as the line color + bg to wm_render
- [x] wmcolor.c (present console; PUTS "red line"/"green line"/"blue line" in red/green/blue; bandc per row exact-color; assert red@row0>0 && green@row1>0 && blue@row2>0) + build.sh recipe + build_all.sh staging
- [x] qwmcolor.ps1 (serial, port 55720) + qwmcolor_shot.ps1 (screendump, ports 55721/55722)
- [x] Build clean (kernel build_efi.sh)
- [x] VERIFIED `linux /wmcolor`: wmcolor-17 three-colored-lines r=07 g=38 b=83 + exit 0 (each line's color present in its row; r=7 low on row0 = a desktop-flip-race on the first readback, but the screenshot confirms all three render cleanly)
- [x] SCREENSHOT delivered: console with "red line" (red), "green line" (green), "blue line" (blue) + blue cursor
- [x] NO regression (single-probes): boot PASS; wmterm-17 (top0=19/top1=38 unchanged), wmpipe-17, wmwrap-17, wmstream-17, wmexec-17, wmtwo-17 (all six consoles behavior-identical for single-color)
- [x] full qreg ALL-REG-PASS (True, clean 1132B solo run) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.135.0 -> 3.136.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (per-line console color ring)
