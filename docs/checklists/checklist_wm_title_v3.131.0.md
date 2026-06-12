# Checklist — v3.131.0: window titles (+ correcting the cow2 root-cause hypothesis)

- [x] Re-verify v3.130 hypothesis BEFORE touching the scheduler: read the LSTAR handler (amni_linux_syscall_entry) -> it runs the syscall handler on the CALLING GUEST's own stack (no dedicated kernel stack switch) -> parent/child stacks are SEPARATE -> the "shared kernel stack clobber" hypothesis is DISPROVEN
- [x] Decide: do NOT edit the crown-jewel scheduler on a disproven theory; correct the record; ship a safe capability (window titles)
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_title_v3.131.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.131.bak)
- [x] efi_syscalls.c: g_wtitle[WM_MAXW][24] + efi_wm_title(id,str) (bounded copy + wm_composite) + AMNI_WM_TITLE ioctl 0x4157000D {id,str_ptr}; wm_draw_one + wm_draw_one_to draw the title via kgo_text(scale 2) at (x+6,y+4) ONLY if g_wtitle[i][0]!=0; present resets g_wtitle[id][0]=0; moved the kgo_text extern decl above the draw functions
- [x] wmtitle.c (present a title-less 120x70 window; before=title-bar white count=0; AMNI_WM_TITLE "Amni17"; after=title-bar white count>=20) + build.sh recipe + build_all.sh staging
- [x] qwmtitle.ps1 (serial, port 55700) + qwmtitle_shot.ps1 (screendump, ports 55701/55702)
- [x] Build clean (kernel build_efi.sh; wmtitle built+staged)
- [x] VERIFIED `linux /wmtitle`: wmtitle-17 title-drawn-in-bar after=380 + exit 0 (title bar had 0 white px before, 380 after)
- [x] SCREENSHOT delivered: a window with "Amni17" rendered in its title bar
- [x] NO regression (single-probes): wmtext-17, wmclose-17, wmown-17, wmdrag-17, wmresize-17, wmterm-17, node True/True, boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.130.0 -> 3.131.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (title ioctl + corrected cow2 root-cause: separate stacks, real cause needs a trace)
