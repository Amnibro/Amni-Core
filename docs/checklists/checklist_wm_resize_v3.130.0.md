# Checklist — v3.130.0: WM window resize (+ cow2 multi-yield hypothesis)

- [x] Analyze (A) cow2 multi-yield: lx_park setjmp's its kernel stack frame; parent runs on the SAME shared kernel stack between yields, clobbering it; resume longjmps into the clobbered frame -> works once, breaks on repeat. Root-cause HYPOTHESIS (not faked): shared-kernel-stack coroutine clobber. Fix = per-task kernel stacks OR register-snapshot resume -> scheduler rework, deferred (gate the crown jewel)
- [x] Decide: ship (B) window-resize (clean, safe, visible); document (A) hypothesis
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_resize_v3.130.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.130.bak)
- [x] efi_syscalls.c: efi_wm_resize(id,w,h,fill) (clamp w<=160/h<=110/w*h<=WSURF_MAX; set w/h/winw/winh; fill g_wbuf; reset g_wt_n; wm_composite) + AMNI_WM_RESIZE ioctl 0x4157000C {id,w,h,fill}
- [x] wmresize.c (present 100x60 green; before=px(ox+130,oy+70)=desktop bg; RESIZE to 150x80 blue; after=px(same)=blue; assert before!=blue && after==blue && center blue) + build.sh recipe + build_all.sh staging
- [x] qwmresize.ps1 (serial, port 55696) + qwmresize_shot.ps1 (screendump, ports 55697/55698)
- [x] Build clean (kernel build_efi.sh; wmresize built+staged)
- [x] VERIFIED `linux /wmresize`: wmresize-17 window-grew-covers-new-area + exit 0 (a point outside the 100x60 window is inside after resize to 150x80)
- [x] SCREENSHOT delivered: the grown 150x80 window (blue fill, refit title bar/border)
- [x] NO regression (single-probes): wmterm-17, wmpipe-17, wmwrap-17, wmclose-17, wmown-17, wmdrag-17, node True/True, boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.129.0 -> 3.130.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (resize ioctl + cow2 multi-yield root-cause hypothesis)
