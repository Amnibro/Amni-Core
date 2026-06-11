# Guardian Council — v3.74.0: /dev/fb0 — a real LINUX program draws to the screen

Honest "a Linux app draws on screen" step (the Windows GDI path already does its own; this is the LINUX fbdev path). open(/dev/fb0)+ioctl(geometry)+mmap(framebuffer)+write pixels → on screen.

## Architect
New FK_FBDEV fd kind. efi_sys_open matches "/dev/fb0" → FK_FBDEV fd. mmap of it returns the GOP framebuffer base (gG.fb, shared like FK_MEMFD — writes land on the real screen). ioctl FBIOGET_VSCREENINFO(0x4600)/FBIOGET_FSCREENINFO(0x4602) fill the fb_var/fb_fix structs (width/height/bpp + line_length/smem_len). The linux-side efi_syscalls needs gG.fb/stride/w/h/bgr — add an exported setter amni_efi_set_framebuffer(base,stride,w,h,bgr) called from efi_main after gG is set; store in statics.

## Sentinel
mmap(/dev/fb0) returns the ACTUAL framebuffer (no copy) — writes are live. close must NOT free it (it's the GOP fb, not ours to free — FK_FBDEV no-free branch like FK_MEMFD). fbtest must clip writes to w/h. Additive kind → existing fds untouched. boot_smoke/qreg/qrg green. The framebuffer setter is read-only plumbing; no boot-path change.

## Scholar
fbdev structs: fb_var_screeninfo (xres@0, yres@4, ..., bits_per_pixel@24) and fb_fix_screeninfo (smem_len@..., line_length@..). For a minimal fbtest we only need xres/yres/bpp (var) + line_length/smem_len (fix). Zero the struct, set the few fields the program reads. stride is in BYTES (line_length = stride_px*4).

## Engineer
1. FK_FBDEV kind + amni_efi_set_framebuffer setter (efi_syscalls + header) + call in efi_main. 2. efi_sys_open "/dev/fb0" → FK_FBDEV. 3. mmap_fd: FK_FBDEV → return fb base. 4. ioctl(16): FBIOGET_VSCREENINFO/FSCREENINFO fill structs (linuxabi case 16 or efi handler). 5. close: FK_FBDEV no-free. 6. fbtest.c: open/dev/fb0→ioctl geometry→mmap→draw rect (body+titlebar+border) at a clipped offset→readback via mapping→fbtest-ok-17. Add to qreg.

## Pathfinder
Ship /dev/fb0 verified by fbtest = a real LINUX binary's pixels on the display (the honest Linux-on-screen step). Scope: a Linux software-compositor process scanning out via /dev/fb0 (needs multiprocess), double-buffering, DRM/KMS, GPU. Be precise: this is the LINUX framebuffer path, distinct from the existing Windows GDI windows.

## Verdict
MAJORITY: implement /dev/fb0 (open+mmap-returns-fb+geometry ioctls+no-free close) with a framebuffer setter from efi_main (Architect/Engineer), live-fb + no-free + clip safety (Sentinel), verified by fbtest reading back its own drawn pixels (Pathfinder). Honest framing: LINUX fbdev path.
