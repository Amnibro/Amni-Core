# Guardian Council — v3.159.0: node-fork integration probe (lazy/selective #PF-COW over a multi-page parent region)

Question: how to take the next REAL step toward node-fork (design doc step 5, the Electron unlock) without touching boot/node/cow2?

## Architect
v3.158 proved the frame allocator copies ANY faulting page. The node-fork property we still owe is SELECTIVITY: a child maps the parent's whole region read-only, but only the pages it WRITES get private copies; untouched pages stay shared with the parent (that is the whole reason fault-driven COW beats eager copy for node's 52MiB). Build `amni_sub_nodecow_probe`: a contiguous 4-page parent region mapped RO in a child set; the child writes 2 of 4 pages, reads the other 2; verify exactly 2 faults, 2 copies, the 2 written pages private + parent unchanged, the 2 untouched pages STILL pointing at the parent frame (shared) and the child reading the parent's real bytes through them. Vote: SELECTIVE multi-page probe.

## Sentinel
Bootability is the law. Reuse the proven save/restore discipline verbatim (sidt/lidt, CR3 save/restore, CR0.WP set/restore, cli/sti) exactly as cowfaultn does. The dispatch change (a copy-base global instead of the hardcoded 3) must keep cowfaultn (mode 1) and cowfault (mode 0) byte-result-identical — set `g_pf_copy_base=3` in cowfaultn so its np math is unchanged. Dispatch is ONLY reached from inside a gated probe's CR3 with the #PF gate installed; boot/node/cow2 never fault into it. Vote: YES, gated + result-preserving.

## Scholar
The distinguishing assertion is the SHARED check: for an un-written window, after restore the child's leaf PD entry must still hold the ORIGINAL parent phys (never repointed, because no fault occurred), and the read the child performed must equal the parent's value (read-through of the shared frame). Reads on a present RO page do NOT fault under CR0.WP (WP only governs supervisor WRITES), so the untouched windows generate zero faults — trap_count==2 is itself the lazy proof. Vote: assert shared-phys + read-through + parent-unchanged per page.

## Engineer
Minimal diff: add one global `g_pf_copy_base`; change the mode-1 np to `pool_base+(g_pf_copy_base+next)*2MiB`; set it to 3 in cowfaultn and 4 in nodecow (4 originals occupy frames 0-3, copies start at frame 4). 4 contiguous windows at va 0x40000000+k*2MiB (GiB 1, slots 0-3) over the existing 16MiB g_pf_pool (7 usable 2MiB frames after alignment; we use 6: 4 orig + 2 copies). New ioctl 0x41570013; tiny nodecow.c marker via fd 2. No new arrays, no kernel-path edits. Vote: smallest viable.

## Pathfinder
This is the bridge probe between "the allocator works" (v3.158) and "a real node fork runs under it" (the final wiring). Proving selective copy-on-write on a contiguous region IS the node-fork semantics in miniature: parent RO, write→private, read→shared. After this, the remaining work is feeding node's ACTUAL region list into the same builder + running the child under the handler — an integration, not a new primitive. Vote: ship the selective probe, name it nodecow-17.

## Verdict — UNANIMOUS
Ship `amni_sub_nodecow_probe` (marker `nodecow-17`): a 4-page contiguous parent region mapped read-only in a child page-table set; the child writes 2 pages, reads 2; verify exactly 2 #PF, 2 allocator copies, written pages private + parent unchanged + child saw its write, untouched pages STILL shared (child PTE == parent phys) + child read-through == parent value + parent unchanged. Gated behind ioctl 0x41570013; cowfault/cowfaultn result-preserved; boot/node/cow2 byte-unchanged. Revert to backup on any break.
