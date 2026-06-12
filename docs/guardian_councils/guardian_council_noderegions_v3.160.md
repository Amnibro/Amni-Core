# Guardian Council — v3.160.0: real-region node-fork COW probe (node-shaped layout: shareable code + RO→COW heap + preserved guard)

Question: how to take the proven selective lazy-COW (v3.159) the final rung toward a REAL node fork, on a node-SHAPED region list, without touching boot/node/cow2?

## Architect
v3.159 proved selective COW on a uniform 4-page region. Node's real address space is NOT uniform — it is a LIST of regions with different policies: a large ET_DYN CODE region (read-only, shareable, never copied), a DATA/HEAP region (read-only→COW, copied per written page), and V8's giant PROT_NONE guard (reserved, never accessed, just preserved). The next probe must build the child set from that heterogeneous list and prove each region gets the RIGHT policy in ONE run. Build `amni_sub_noderegions_probe`: 5 code pages RO+shareable, 3 heap pages RO→COW (write 2 / read 1), 1 guard page not-present+preserved. Vote: node-shaped region-list probe.

## Sentinel
Same save/restore discipline (sidt/lidt, CR3, CR0.WP, cli/sti) verbatim. The only new mechanical need is a bigger frame pool: 5+3 originals + 2 copies = 10 frames > the 16MiB pool's 7. Enlarge g_pf_pool to 32MiB — a static BSS array; cowfaultn/nodecow pbase math and frame indices are unchanged, so they stay byte-result-identical. Dispatch is reached ONLY from inside a gated probe's CR3. Vote: YES, enlarge pool, gate everything.

## Scholar
The decisive assertions: (1) trap_count == ONLY the heap writes (2) — code reads and the guard generate ZERO faults (reads never fault on present RO pages under WP; the guard is never accessed). That single count proves per-region policy. (2) every code page: child read == parent value (read-through) AND its PTE still == parent code phys (shared, never copied). (3) heap written pages private + parent unchanged; un-written heap page still shared. (4) the guard PTE is byte-for-byte preserved (never walked, never copied). Vote: assert fault-count==heap-writes + per-region shared/private/preserved.

## Engineer
Minimal diff: enlarge g_pf_pool 16→32MiB; set g_pf_copy_base=8 (8 originals occupy frames 0-7, copies start at frame 8); reuse the mode-1 dispatch unchanged. Model the guard as a not-present entry (P=0) with phys 0 → assert the slot stays 0 after the run. New ioctl 0x41570014; tiny noderegions.c marker via fd 2 (ok = r==1 && tv==14 && nh==2). No kernel-path edits. Vote: smallest viable.

## Pathfinder
This is the last probe before wiring node's ACTUAL regions. Proving the three policies (share code / COW heap / preserve guard) on a node-shaped synthetic layout means the only remaining work is sourcing node's real region list from the live process and running its fork child under this exact handler — an integration of proven parts, no new primitive. Vote: ship it, name it noderegions-17.

## Verdict — UNANIMOUS
Ship `amni_sub_noderegions_probe` (marker `noderegions-17`): a node-shaped region list in a child page-table set — 5 RO+shareable CODE pages, 3 RO→COW HEAP pages (write 2 / read 1), 1 preserved not-present GUARD page; under the #PF-COW handler verify exactly 2 faults (only heap writes), every code page read-through + shared (PTE == parent phys, 0 copies), heap written→private + parent unchanged, heap un-written→shared, guard PTE preserved verbatim. Enlarge g_pf_pool to 32MiB; g_pf_copy_base=8; cowfault/cowfaultn/nodecow result-preserved. Gated behind ioctl 0x41570014; boot/node/cow2 byte-unchanged. Revert to backup on any break.
