# Guardian Council — v3.130.0: WM window resize (+ cow2 multi-yield root-cause hypothesis)

Question: (A) fix the cow2 multi-yield child-loop, or (B) ship a clean WM capability? Decide by analysis, not bravado.

## Architect
Analysis of (A): the cow2 child parks via lx_park, which setjmp's its KERNEL stack frame, then longjmp_cr3's back to the parent. The parent then runs on that SAME shared kernel stack, clobbering lx_park's saved frame. On resume (lx_run_one amni_longjmp_cr3 to ctx), the child jumps back INTO that clobbered frame → corruption. It works ONCE (first park/resume) and breaks on repeated cycles — exactly the observed symptom (iteration 1 delivers, the rest don't). A correct fix needs per-task kernel stacks OR an explicit guest-register-snapshot resume (like the forkstyle first-start jmp at lx_run_one line 235) instead of longjmp-into-lx_park. That's a scheduler rework, NOT a clean gated change. Vote: do NOT touch the crown-jewel scheduler this iteration; document the hypothesis; ship (B).

## Sentinel
(B) window-resize is efi_syscalls.c only, purely additive: a new ioctl 0x4157000C + one function efi_wm_resize that updates g_wins dims (clamped w<=160,h<=110,w*h<=WSURF_MAX), fills the surface, and recomposites. No existing path changes; wm_composite already redraws everything so growing/shrinking is clean. Vote: SAFE.

## Scholar
Resize must be proven by geometry: present a 100x60 window; pick a point 130px right + 70px down from the origin (OUTSIDE the 104-wide window → desktop bg); resize to 150x80 with a blue fill; the SAME point is now inside the grown window → blue. Assert before!=blue && after==blue && center==blue. That proves the window physically grew to cover new ground. Vote: before/after pixel at a boundary-crossing point.

## Engineer
efi_wm_resize(id,w,h,fill): clamp, set w/h/winw/winh, fill g_wbuf, reset g_wt_n, wm_composite. wmresize.c: present 100x60 green; before=px(ox+130,oy+70); RESIZE 150x80 blue; after=px(same); assert before!=blue && after==blue && center blue → wmresize-17. Vote: ship.

## Pathfinder
Resize completes the window-geometry verbs (present/move/close/resize) — what a tiling/floating WM and a browser's window-size events need. The cow2 multi-yield resume is the documented next frontier with a refined root-cause hypothesis (shared-kernel-stack coroutine clobber) and a concrete fix direction (per-task kernel stacks / register-snapshot resume) — a dedicated, carefully-gated future iteration. Vote: ship resize; park the scheduler rework with the hypothesis.

## Verdict
UNANIMOUS: ship AMNI_WM_RESIZE (0x4157000C {id,w,h,fill}) — additive, geometry-verified, efi_syscalls.c only. Record the cow2 multi-yield root-cause as a tested HYPOTHESIS (shared kernel-stack coroutine frame clobber across yields; fix = per-task kernel stacks or register-snapshot resume), not a proven claim. Verify wmresize-17 + a screenshot + no regression across boot/node/WM(all)/fork/TLS/claude + qreg + suite.
