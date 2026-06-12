# Guardian Council — v3.170.0: verify fk_cr3 covers the COW handler + BSS (the cowgate prerequisite)

Question: the cowgate design doc flagged ONE unverified blocker — does the cow2 child's fk_cr3 map the #PF handler + its data, so a scheduled fault under fk_cr3 doesn't triple-fault? Resolve it safely.

## Architect
The cow2 child CR3 is built by `cow_build2` (ksubstrate.c line 884). Reading it: for the first 16 GiB it IDENTITY-maps every 2MiB page RW (`tgt = v`) except the two COW windows (which map to the copy phys). So all low kernel phys — where g_pf_pool, g_split_pt, and amni_sub_isr_pf live (< 2 GiB with -m 2048) — is identity-mapped RW. The COW machinery IS covered. Prove it host-side. Vote: build a cow2-identical CR3 + walk it for the 3 targets.

## Sentinel
This must be SAFE: a read-only page-table WALK never switches CR3/IDT/CR0, so it cannot fault the live machine. Critically, build the sample CR3 into the SUBSTRATE set (g_sub_pml4/pdpt/pd) via `cow_build2`, NOT into the real cow2 page-table pools (g_win3/g_win4/g_cow2pool) — so no cow2 state is touched and g_lx_cowfork stays byte-identical. Each existing probe rebuilds g_sub_* before use, so reusing it here is harmless. Vote: YES — read-only, substrate-set, no cow2 side effects.

## Scholar
Walk the cow2-identical CR3 for the phys (== VA, identity) of g_pf_pool[0], g_split_pt[0], &amni_sub_isr_pf: PML4 -> PDPT -> (1GiB leaf?) -> PD -> (2MiB leaf?) -> PT -> PTE; count PRESENT and RW for each. Expect 3 present + 3 RW (the identity 2MiB huge pages). r=1 iff all three present+RW. This is the exact reachability the #PF handler needs under fk_cr3. Vote: assert mapped==3 && rw==3.

## Engineer
`amni_sub_fkcov_probe(uint32_t* mapped, uint32_t* rwc)`: cow_build2(g_sub_*, 0x40000000, pbase, 0x60000000, pbase+2MiB) [dummy windows away from the targets]; walk the 3 targets; report present/rw counts. New ioctl 0x4157001D; fkcov.c self-contained. Reuses cow_build2 (the real builder) so the result reflects the real fk_cr3 layout. Vote: one probe + one ioctl.

## Pathfinder
This turns the design doc's lone "unverified" into "host-verified COVERED": the cow2 child CR3 maps the #PF handler + COW BSS RW. Combined with the install-vec14-once simplification, the cowgate insertion's remaining risk is now just the careful marking of one page RO in fk_cr3 + the case-57/60/61 edit — a much smaller, well-scoped crown-jewel change. Vote: ship it, name it fkcov-17, update the design doc to "prerequisite verified".

## Verdict — UNANIMOUS
Ship `amni_sub_fkcov_probe` (marker `fkcov-17`): build a cow2-identical child CR3 via the real `cow_build2` into the SUBSTRATE set (no cow2 state touched), read-only walk it for g_pf_pool / g_split_pt / amni_sub_isr_pf, and report mapped==3 + rw==3 → the #PF handler + COW BSS are reachable RW under fk_cr3. Gated behind ioctl 0x4157001D; read-only (no CR3/IDT/CR0 change); linuxabi.c untouched. Update the design doc: prerequisite VERIFIED. Revert to backup on any break.
