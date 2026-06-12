# Checklist — v3.126.0: a scrolling multi-line text window (terminal/console basis)

- [x] Scan: AMNI_WM_TEXT draws one string; need an appending+scrolling line region; kgo_text draws into g_wbuf; FILL clears
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_terminal_v3.126.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.126.bak)
- [x] efi_syscalls.c: g_wtext[WM_MAXW][6][20] + g_wt_n[WM_MAXW] + efi_wm_puts(id,fg,bg,str) (append; shift-up scroll when full; clear surface to bg; redraw all lines via kgo_text @ ry=4+i*10; wm_composite) + AMNI_WM_PUTS ioctl 0x4157000A {id,fg,bg,str_ptr} + g_wt_n[id]=0 reset on present
- [x] wmterm.c (present 160x100 dark window; puts "1".."666666" fill 6 lines; bandcount row0=top0 + row5=bot; puts "7777777" scroll; bandcount row0=top1; assert top0>0 && bot>0 && top1>top0) + build.sh recipe + build_all.sh staging
- [x] qwmterm.ps1 (serial, port 55680) + qwmterm_shot.ps1 (screendump, ports 55681/55682)
- [x] Build clean (kernel build_efi.sh; wmterm built+staged)
- [x] VERIFIED `linux /wmterm`: wmterm-17 six-lines-scrolled top0=19 top1=38 + exit 0 (multi-line rendered; row0 pixel count doubled "1"->"22" = scroll proven)
- [x] SCREENSHOT delivered: a console window showing 22/333/4444/55555/666666/7777777 ("1" scrolled off the top)
- [x] NO regression (single-probes): wmtext-17; wmclose-17; wmown-17; clockwin-17; node True/True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.125.0 -> 3.126.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (AMNI_WM_PUTS scrolling console)
