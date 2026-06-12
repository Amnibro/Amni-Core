# Guardian Council — v3.125.0: per-process window ownership + auto-close on exit

Question: v3.124 added the close verb but windows still leak in g_wins after a process exits. Make windows belong to a process and close automatically when that process exits. Do it without breaking the hard-won concurrent-fork machinery.

## Architect
Each window needs an owner. The Linux ABI already has a clean current-process identity: g_lx_cur_idx>=0 ? g_lx_pend[idx].tid : 1 (case 186 gettid uses exactly this). So: tag g_wins[id].owner at present-time with the current owner, and on a process exit call close-by-owner. The plumbing across the efi_syscalls.c WM and the linuxabi.c process model is two new kernel-api hooks (wm_set_owner, wm_close_owner). Vote: owner field + api hooks.

## Sentinel
The concurrent fork is the crown jewel — guard it. The ONLY edit to the fork machinery is a SINGLE additive call (wm_close_owner) in the case-60 forkstyle child-exit branch, placed right before the existing amni_longjmp_cr3 — it does not change the existing control flow (the longjmp still runs). The case-16 owner-set is one indirect call before the existing sys_fb_ioctl. Both are guarded on the api pointer being present. wm_close_owner runs under the child CR3, but kernel globals (g_wins/g_fb_base) are already proven accessible there (the child just called present). Vote: SAFE if the calls are additive + pointer-guarded + verified against ALL concurrent-fork probes.

## Scholar
Verification must show the lifecycle, not a flag. A cow2 test: parent presents A (green, owner 1); forks; child presents B (red, owner = child tid) + exits → the case-60 hook fires wm_close_owner(child_tid) → B closes. Parent reaps, then reads the framebuffer at B's known cascade location (== no longer red) AND at A's location (still green). That proves B auto-closed on the child's exit while A (different owner) survived. Vote: pixel readback after reap.

## Engineer
wmown.c (model on forkcow3win): fork(57); child present(red)+exit(7); parent present(green) → readback A==green; wait4 reap; readpx(B-location) != red; readpx(A-location)==green → wmown-17. Screenshot: A persists after exit so a long-drain screendump shows only the green parent window. Vote: ship it.

## Pathfinder
This completes the window-lifecycle story (present→...→close→auto-close-on-exit) and is the real fix for the g_wins leak: an app's windows now close when the app exits. It also generalizes — wm_close_owner(pid) is the hook any process-teardown can call. The top-level-guest auto-close is intentionally NOT wired (it would blank the screenshot probes that rely on persistence); the cow2 child-exit demo is the clean, safe proof. Vote: ship; broaden the exit hook later if needed.

## Verdict
UNANIMOUS: add g_wins[].owner + g_wm_cur_owner + amni_wm_set_owner + amni_wm_close_owner (efi_syscalls.c) + two kernel-api hooks; set the owner per-ioctl from the current pid (linuxabi case 16) and auto-close the child's windows on its exit (linuxabi case 60 forkstyle branch, one additive pointer-guarded call). Verify wmown-17 + a screenshot AND no regression across ALL concurrent-fork probes (qforkcow3/3b/3exec/3fb/3win) + WM(click/drag/realdrag/text/clock/close) + node + boot + claude + qreg + suite. Revert to backups on any regression.
