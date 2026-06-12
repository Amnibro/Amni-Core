# Guardian Council — v3.169.0: cowgate scheduled-fork DESIGN + 4KiB-granular fork COW isolation

Question: the only remaining node-fork piece is the SCHEDULED cow2 + #PF. After a read-only analysis of the scheduler, is a clean contained insertion available — or do we ship the design + a safe win?

## Architect
The read-only analysis (linuxabi.c lx_run_one/lx_park/case 57/60/61) shows the cow2 child resumes by switching to fk_cr3 with interrupts ON and parks by switching back to the parent CR3. A cowgate would need the #PF handler + its data (g_split_pt/g_pf_pool) mapped under fk_cr3, a target page marked RO in fk_cr3 (a post-fork walk), and CR0.WP set for the child's slice. The simplification: since only the child has a RO page, vec14 + CR0.WP can be installed ONCE for the whole cowlazy run (no per-slice toggle). Vote: the integration is well-understood — capture it in a design doc.

## Sentinel
Every requirement that remains touches the CROWN JEWEL: marking a page RO in fk_cr3 (or editing amni_sub_fork2_cr3n to share-RO instead of eager-copy), and guaranteeing the COW BSS is mapped under fk_cr3 — UNVERIFIED, and a wrong PTE under a live scheduled child triple-faults. The edit lives in case 57/60/61, the cow2 fork node's multiprocess future depends on. The proven primitives all run in CONTAINED gated probes with full save/restore; the scheduled version runs inside the live scheduler where save/restore is far harder to guarantee. Vote: DO NOT edit the scheduler speculatively in an autonomous loop — ship the design doc + a safe win.

## Scholar
A safe, genuinely-new win that advances realism: 4KiB-granular fork isolation. Real node pages are 4KiB, but every prior fork probe used 2MiB huge pages. Reuse the v3.165 split machinery (g_split_pt) + mode-2 live-leaf-PTE COW in a 2-CR3 isolation: split a 2MiB region into 4KiB PTEs, mark ONE 4KiB page RO, the child writes it -> mode-2 4KiB COW -> private 4KiB copy, parent's 4KiB page unchanged. Assert one fault, the child saw its write, the copy holds it + preserved the page's rest, the leaf repointed off the parent, and the parent's 4KiB original is unchanged. Vote: 4KiB-granular fork isolation.

## Engineer
forkcow4k: child CR3 = g_sub_pml4 with g_sub_pd[1][0] -> g_split_pt (a 4KiB PT mapping VA 0x40000000's 2MiB to a pool block); target 4KiB page RO; g_pf_mode=2, g_pf_live_pte=&g_split_pt[idx], g_pf_live_copy=a 4KiB frame; switch to child, write, switch back to firmware (parent), verify. New ioctl 0x4157001C; forkcow4k.c self-contained. No linuxabi.c edit. Vote: one probe + one ioctl + the design doc.

## Pathfinder
This iteration delivers two honest things: (1) a complete design of the scheduled cowgate integration (the analysis, the simplification, the precise risks) — a real deliverable that turns the last piece from "unknown" into "understood, pending careful insertion"; and (2) 4KiB-granular fork isolation, a realism step toward real node pages. The scheduled insertion is left for a careful dedicated effort. Vote: ship both.

## Verdict — UNANIMOUS
Ship the cowgate scheduled-fork DESIGN DOC (docs/design/cowgate_scheduled_fork_design.md — the lx_run_one/lx_park analysis, the install-once-vec14 simplification, the fk_cr3-must-map-the-COW-BSS requirement, the crown-jewel risk → defer the insertion) + `amni_sub_forkcow4k_probe` (marker `forkcow4k-17`): split a 2MiB region into 4KiB PTEs, mark one 4KiB page read-only in a child CR3, the child writes it -> mode-2 4KiB COW -> private 4KiB copy, parent's 4KiB page unchanged. Gated behind ioctl 0x4157001C; linuxabi.c (the crown jewel) NOT edited. Revert to backup on any break.
