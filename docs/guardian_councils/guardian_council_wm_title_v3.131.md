# Guardian Council — v3.131.0: window titles (+ correcting the cow2 root-cause hypothesis)

Question: attempt the cow2 multi-yield scheduler fix, or ship a safe rung? First re-verify the v3.130 hypothesis before touching the crown jewel.

## Architect
Re-reading the LSTAR handler (amni_linux_syscall_entry) settles it: it saves the guest rsp to a global but does NOT switch to a dedicated kernel stack — the C syscall handler (and lx_park/lx_run_one) runs on the CALLING guest's OWN stack, below its rsp. So the parent runs on the parent's stack and the child's lx_park frame lives on the CHILD's stack — they are SEPARATE. The v3.130 "shared kernel stack clobber" hypothesis is DISPROVEN. The real root cause of the multi-yield bug is unknown and needs a live serial trace of the 2nd resume (Y/Z/q markers via g_lx_systrace). Vote: do NOT edit the scheduler on a disproven theory; correct the record; ship a safe capability.

## Sentinel
Window titles are efi_syscalls.c only, additive, and GATED: the title is drawn only when g_wtitle[id][0] != 0. Every existing window presents with no title (reset to empty on present), so wm_draw_one/wm_draw_one_to behave byte-identically for them — no regression. The kgo_text extern had to move above the draw functions (it was declared later); a duplicate identical extern is harmless. Vote: SAFE.

## Scholar
Verify by pixels in the TITLE BAR specifically: present a window (title-less), count white pixels in the title-bar band (before = 0, the bar is solid color); set the title "Amni17"; re-count (after >= 20 = the glyphs are there). That isolates the title rendering from the surface. Vote: title-bar white-pixel band before/after.

## Engineer
g_wtitle[8][24]; efi_wm_title(id,str) bounded-copies + wm_composite; wm_draw_one/_to draw the title via kgo_text(scale 2) at (x+6,y+4) after the title-bar fill, only if a title is set; AMNI_WM_TITLE ioctl 0x4157000D {id,str_ptr}; present resets the title. wmtitle.c asserts before==0 && after>=20 → wmtitle-17. Vote: ship.

## Pathfinder
Titles are what every window has — a browser tab, an app name, a terminal's cwd. With present/move/close/resize/title, the WM now has the full window-chrome verb set. The cow2 multi-yield resume stays parked, now with the record corrected (separate stacks) and the next step pinned (a live serial trace, not a blind edit). Vote: ship titles; keep honesty on the scheduler.

## Verdict
UNANIMOUS: ship AMNI_WM_TITLE (0x4157000D {id,str_ptr}) — additive, gated on a title being set, title-bar-verified. CORRECT the v3.130 hypothesis: the LSTAR handler runs on the guest's own stack, parent/child stacks are SEPARATE, so the shared-stack clobber theory is wrong; the real multi-yield root cause needs a live serial trace (deferred). Verify wmtitle-17 + a screenshot + no regression across boot/node/WM(all)/fork/TLS/claude + qreg + suite.
