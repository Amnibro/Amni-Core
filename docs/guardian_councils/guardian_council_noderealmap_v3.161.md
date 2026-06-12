# Guardian Council — v3.161.0: source node's REAL region list (snapshot node's loaded layout)

Question: how to make the kernel REPORT node's ACTUAL loaded layout (the missing half of the final node-fork wiring), without disturbing node/boot?

## Architect
v3.160 proved the per-region COW policy on a SYNTHETIC node-shaped list. The remaining half is SOURCING the list from a real node process. The kernel already records it: `lx_window_alloc(vstart,span)` sets `[g_win_lo,g_win_hi)` = node's full ET_DYN image extent and `g_mmap_bump` grows as node mmaps its JS heap + the (capped) V8 guard; `g_lx_stack_vbase` is the stack window. The problem: the next program's load resets these. So SNAPSHOT the departing big program's final layout when the next program loads, and report it via a gated ioctl. Vote: snapshot + report.

## Sentinel
The snapshot lives in `amni_efi_syscalls_set_window`, which IS on node's load path — so it must be ADDITIVE ONLY: it may write NEW globals (g_bm_*, g_cur_big) but must NOT change g_win_lo/g_win_hi/g_mmap_bump or any control flow. node's load/mmap behavior stays byte-for-byte; only extra bookkeeping is added. The report is a read-only ioctl, fully gated. Vote: YES, additive-only on the load path, re-verify node green.

## Scholar
The snapshot must capture the departing program's FINAL mmap top (node's heap grew during its run), so record `g_bm_mmap_top = g_mmap_bump` at the moment the NEXT set_window fires (before reset). Image base/extent and the mmap base (aligned image-hi) are known from the departing g_win_lo/g_win_hi. Stack vbase comes from `amni_linux_stack_vbase()` (still holds the departing program's stack when the next program's set_window runs, since set_stack_win runs later in load). Gate the snapshot on "departing program was big" (span >= 1MiB) so the tiny probe doesn't overwrite node's snapshot. Vote: capture image+mmap+stack of the last big program.

## Engineer
Minimal: in set_window, if the departing program was big (g_cur_big && g_win_hi), record g_bm_img_lo/hi, g_bm_mmap_base=align(g_win_hi), g_bm_mmap_top=g_mmap_bump, g_bm_stack=amni_linux_stack_vbase(), g_bm_valid=1; then set the new window + g_cur_big=((hi-lo)>=0x100000). New ioctl 0x41570015 writes nregions/valid/img_lo/img_size/mmap_base/mmap_extent/stack into a 56-byte arg buffer. noderealmap.c runs AFTER node, reads it, asserts valid + node-sized image + non-zero mmap + stack. Vote: one set_window block + one ioctl.

## Pathfinder
This closes the sourcing gap: after this, the kernel can hand the noderegions builder node's REAL extents (image to share, heap to COW, guard to preserve, stack to COW). The final fork wiring then = build the child set from g_bm_* + run the child under the #PF-COW handler. Honest scope: this proves SOURCING (read node's real layout); it does not yet run a forked node child. Vote: ship it, name it noderealmap-17, state the honest boundary.

## Verdict — UNANIMOUS
Ship the node-layout snapshot + report: `amni_efi_syscalls_set_window` records the departing BIG program's final layout (image base+extent, mmap base+extent, stack vbase) into g_bm_* (additive-only; node load byte-unchanged); a gated ioctl 0x41570015 reports it; `noderealmap` runs after node and verifies the kernel sourced node's REAL region list (valid + node-sized image + non-zero heap mmap + stack). Marker `noderealmap-17`. Boot/node/cow2 behavior byte-unchanged. Revert to backup on any break.
