# Guardian Council — v3.124.0: windows can be closed (the missing WM verb)

Question: the WM toolkit has present/decorate/place/click/focus/raise/zorder/drag/text/fill but NO close — a window can never be removed (it leaks in g_wins). Add a close verb. Scope it safely.

## Architect
Close is the foundational primitive under per-process window cleanup. A window must be removable: free its g_wins slot, recomposite the front buffer (wm_composite) so it disappears, and the main-loop bb-blit (amni_wm_blit, v3.123) naturally skips a used=0 slot so it vanishes from the displayed back buffer too. Pass focus to the topmost remaining window. Vote: efi_wm_close(id) + AMNI_WM_CLOSE ioctl.

## Sentinel
Bootability first. This must be PURELY ADDITIVE: a new ioctl request number (0x41570009) + two new static functions (efi_wm_close, efi_wm_count). NO existing path (present/click/move/poll/inject/text/fill, wm_composite, amni_wm_blit, fb ioctls, mmap) is modified. So boot/node/forkexec/all WM probes are byte-unchanged. The only behavior: a program that explicitly closes a window removes it. Vote: SAFE — additive only.

## Scholar
Verification must be real, not a return-code. Present two windows A(green)+B(red); read the FRONT buffer (via /dev/fb0) at an A-only point (==green) and a B-only point (==red); CLOSE B; the ioctl returns live count (2->1); re-read: A-only still green, B-only now != red (recomposited to desktop bg). That proves removal by pixels AND count. The window surfaces are copied verbatim into the framebuffer, so the test can compare the exact ARGB it wrote (bgr-independent). Vote: pixel + count readback.

## Engineer
wmclose.c: present A + B, snapshot both pixels, close B via ioctl 0x41570009 {id -> closed@4, count@8}, re-snapshot, assert (ida>=0 && idb>=0 && apx==GREEN && bpx==RED && closed && count==1 && apx2==GREEN && bpx2!=RED) -> wmclose-17. Screenshot: A persists after exit (g_wins not freed on exit) so a long-drain screendump cleanly shows only A. Vote: ship it.

## Pathfinder
This is the verb apps need to close their own windows, and the building block for the next rung: on a Linux process exit, auto-close the windows it owns (needs owner tagging + an exit hook into the WM — moderate, touches the fork/exit machinery, so do it deliberately next, not bundled here). Vote: ship close now; per-process ownership/auto-cleanup is the follow-up.

## Verdict
UNANIMOUS: add efi_wm_close + AMNI_WM_CLOSE ioctl 0x41570009 {id -> closed, count} — purely additive, verified by pixel + live-count readback + a screenshot of the surviving window. Per-process auto-cleanup-on-exit is the explicitly-noted next rung (needs owner tagging + a safe exit hook). Verify no regression across boot/node/WM(click/drag/realdrag/text/clock)/fork/TLS/claude + qreg + suite.
