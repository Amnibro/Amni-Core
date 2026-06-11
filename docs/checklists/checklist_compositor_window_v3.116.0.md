# Checklist — v3.116.0: a Linux process presents a WM-managed window (raw pixels -> real windowing)

- [x] Scan: compositor.h/compositor.c layer API + the `compose` demo (kernel-side decorated window) + the fb ioctl handler (efi_sys_fb_ioctl)
- [x] Design: a Linux-reachable window-create path = new ioctl AMNI_WM_PRESENT (0x41570001) on /dev/fb0 {surf,w,h,out_x,out_y}; kernel decorates (title bar+border) + places (cascade) + blits the surface
- [x] Guardian council (docs/guardian_councils/guardian_council_compositor_window_v3.116.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.116.bak)
- [x] efi_syscalls.c: efi_wm_present (cascade 40+n*40 wrap@8; title bar tb=24 + 1px border; surface blit; all fb-clipped; bounds w/h<=2000) + wm_pack (bgr-aware) + the 0x41570001 ioctl case on FK_FBDEV
- [x] forkcow3win.c (parent forks; each process draws a solid surface [parent GREEN, child RED] + ioctls present + reads back its window: surface px==color && titlebar px!=color) + build.sh recipe + build_all.sh staging
- [x] qforkcow3win.ps1 (serial, port 55650) + qforkcow3win_shot.ps1 (screendump, port 55648/55649)
- [x] Build clean; forkcow3win staged
- [x] BUG caught+fixed (honest): the ioctl syscall returns 0 on success (case 16 maps truthy sys_fb_ioctl->0; fbtest checks ==0) -> client's `!=1` check wrongly failed -> ignore the ioctl return, verify via pixel readback
- [x] VERIFIED `linux cow2:/forkcow3win`: forkcow3win-17 two-managed-windows-composited + exit 0 (two processes, two decorated WM-placed windows GREEN@40,40 + RED@80,80, both readback-verified, child reaped status 7)
- [x] SCREENSHOT captured (screendump->PPM->PNG) + delivered to the maintainer (two cascaded title-barred windows)
- [x] NO regression: node True/True, boot_smoke PASS (efi_syscalls.c change is additive: a new ioctl req; existing 0x4600/0x4602/input/mmap untouched)
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.115.0 -> 3.116.0
- [x] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored)
