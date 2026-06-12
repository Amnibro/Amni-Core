# Guardian Council — v3.168.0: selective fork isolation over node's REAL image + heap (the capstone)

Question: every mechanism + isolation is proven; tie them together over node's ACTUAL address space — share node's real image, COW heap, parent unchanged.

## Architect
The capstone unifies v3.163 (the child shares node's REAL image phys) and v3.167 (selective parent/child isolation). Build a child CR3 mapping several slices of node's REAL image read-only-shareable plus pool heap pages read-only->COW; the parent is the live firmware CR3 (node's image identity-mapped). The child reads node's real image (zero faults, shared) and writes the heap (COW); switching back to the parent proves node's image AND the parent heap are untouched. Vote: noderealfork over node's real regions.

## Sentinel
Safety boundary (unchanged from v3.163): node's image phys persists and a READ-ONLY mapping of it is safe (no write, no free). The heap is POOL-backed (writing node's live heap is unsafe). The probe runs only after node has populated g_bm_* and saves/restores the firmware CR3 + test IDT + CR0. It touches no existing/cow2 path. Vote: YES, real image read-shared + pool heap COW, firmware-CR3 parent restored.

## Scholar
Decisive assertions: capture direct kernel reads of three of node's real image pages (kref[k]) before the switch; the child reads the same three pages (ci[k]) and asserts ci[k]==kref[k] with ZERO faults on them and the child PTEs still pointing at node's image phys; the two heap writes each fault (exactly two faults total) into private copies; and after switching back to the parent CR3, node's three image pages still read kref[k] (unchanged) and the two heap originals still read their initial values. ci[k]==kref[k] proves the child shared node's GENUINE image; the all-unchanged check proves isolation. Vote: assert real-image-shared + selective heap COW + parent (image+heap) unchanged.

## Engineer
Reuse the v3.163 noderealcow pattern (amni_efi_get_sourced -> g_bm_img_base, 2MiB-align, map RO) extended to 3 image pages + 2 heap pages, the mode-1 COW (copy_base=2), and the test IDT. New `amni_sub_noderealfork_probe`; returns -3 if node hasn't run. New ioctl 0x4157001B; noderealfork.c runs after node. Vote: one probe + one ioctl.

## Pathfinder
This is the literal shape of a node fork: share node's ~50MiB image read-only, copy-on-write only the heap pages the child writes, leave the parent completely intact — demonstrated over node's REAL running address space. The only remaining work is the SCHEDULED lifecycle (the child as a time-sliced cow2 process with the #PF gate live across its slices), the deferred deep integration. Vote: ship it, name it noderealfork-17, the capstone of the proven-over-real-node arc.

## Verdict — UNANIMOUS
Ship `amni_sub_noderealfork_probe` (marker `noderealfork-17`): a child CR3 maps 3 slices of node's REAL image read-only-shareable + 2 pool heap pages read-only->COW; the child reads node's real image (0 faults, ci==kref, shared) + writes 2 heap pages (COW, private); switching back to the parent (firmware CR3) verifies node's 3 image pages AND the 2 heap originals are unchanged. = selective fork isolation over node's ACTUAL address space. Gated behind ioctl 0x4157001B; node prerun; touches no existing/cow2 path; firmware CR3 + IDT + CR0 saved/restored. HONEST: image = node's real phys (RO-share, read); heap = pool frames (writing node's live heap is unsafe); the SCHEDULED cow2 + #PF is the remaining deferred integration. Revert to backup on any break.
