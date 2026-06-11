# Guardian Council — v3.116.0: a Linux process presents a WM-managed window — from raw pixels to real windowing

Question: v3.115 had processes scribble raw pixels to /dev/fb0. A real GUI app doesn't pick screen coordinates — it hands a surface to the window system, which DECORATES (title bar/border) and PLACES it. Add a window-create path reachable from a Linux process.

## Architect
The compositor (`compositor.c` layer API) and the `compose` demo (decorated window blit) are kernel-side. The clean, minimal Linux-reachable path: a new ioctl on the existing `/dev/fb0` device — `AMNI_WM_PRESENT` (req `0x41570001`) — taking a struct `{surf_ptr, w, h, out_x, out_y}`. The kernel `efi_wm_present` picks a position (cascade: `40 + n*40`, wrapping at 8), draws a title bar + 1px border (the WM decoration), blits the client surface inside, and returns the assigned (x,y). The process supplies CONTENT; the WM supplies DECORATION + PLACEMENT — the real division of labor.

## Sentinel
The new ioctl is a fresh req number on `FK_FBDEV`; the existing `0x4600`/`0x4602`/input ioctls and the fb mmap path are untouched (purely additive). `efi_wm_present` bounds-checks w/h (≤2000) and clips every blit to the framebuffer extent. It runs in the caller's address space (the surface ptr is the caller's mapped memory; the framebuffer is identity-mapped) — so it works for both the parent's program CR3 and a cow2 child's fk_cr3. VERIFY node + boot + fbtest + compose + the fork probes stay green (efi_syscalls.c is core).

## Scholar
The probe `linux cow2:/forkcow3win`: parent forks; each process draws a solid surface (parent GREEN, child RED) and ioctls `AMNI_WM_PRESENT`; each reads back its window from the fb — the surface pixel == its color AND the title-bar pixel != its color (decoration present). `forkcow3win-17 two-managed-windows-composited` + exit 0; a screendump shows two cascaded, title-barred windows (GREEN @40,40 from the parent; RED @80,80 from the child) — delivered to the maintainer. A bug caught + fixed honestly: the ioctl syscall returns 0 on success (Linux convention; `case 16` maps a truthy sys_fb_ioctl → 0), so the client's `!=1` check wrongly failed — fixed to ignore the return and verify via pixel readback (matching fbtest's `==0`).

## Engineer
efi_syscalls.c: `efi_wm_present` (cascade placement + title-bar/border decoration + surface blit, all fb-clipped) + `wm_pack` (bgr-aware color) + the `0x41570001` ioctl case on FK_FBDEV. forkcow3win.c (parent + child each present a window + verify via readback) + build.sh + build_all.sh staging + qforkcow3win.ps1 (serial) + qforkcow3win_shot.ps1 (screendump). No other kernel files touched.

## Pathfinder
This is real windowing: a process hands the WM a surface, the WM decorates + places it, and two concurrent processes each get their OWN managed window — the literal shape of a desktop (a compositor placing app windows). Combined with the concurrent-fork arc, Amni-Core now has windowed multi-process. Next: input routing (clicks → the focused window), window move/raise, and a longer-lived app that redraws; then a real toolkit (toward browser/Electron/Steam).

## Decision
UNANIMOUS: ship the WM-present ioctl. VERIFIED `forkcow3win-17 two-managed-windows-composited` + exit 0 (two processes, two decorated WM-placed windows, both readback-verified) + screenshot delivered. Additive to the fb ioctl path; NO regression (node True/True, boot PASS, qreg ALL-REG-PASS). Shipped v3.116.0.
