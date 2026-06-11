# Checklist — v3.74.0: /dev/fb0 (a real LINUX program draws to the screen)

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.74.md)
- [x] Backups → backups/{linuxabi.c,efi_syscalls.c,efi_main.c}.v3.74.0.bak
- [x] FK_FBDEV fd kind + amni_efi_set_framebuffer(base,stride_bytes,w,h,bgr) setter (efi_syscalls + exec.h/efi_syscalls.h) + call from efi_main after gG set
- [x] efi_sys_open "/dev/fb0" → FK_FBDEV fd
- [x] mmap_fd: FK_FBDEV → return the GOP framebuffer base (shared, no copy)
- [x] ioctl FBIOGET_VSCREENINFO(0x4600)/FBIOGET_FSCREENINFO(0x4602) → fill fb_var (xres/yres/bpp) + fb_fix (line_length/smem_len)
- [x] close: FK_FBDEV no-free branch (never free the GOP framebuffer)
- [x] programs/fbtest.c (open /dev/fb0 → ioctl geometry → mmap → draw clipped rect (body+titlebar+border) → readback via mapping → fbtest-ok-17) + build.sh + build_all staging
- [x] VERIFY: fbtest-ok-17, exit 0, ENOSYS none (+ visible rect on USB boot)
- [x] Add fbtest to qreg
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS, qrg recursive=True
- [x] HONEST framing: LINUX fbdev path (distinct from existing Windows GDI windows)
- [x] changelog + node_plan + arch-map + version 3.74
- [ ] commit + push + ScheduleWakeup ≈90s
