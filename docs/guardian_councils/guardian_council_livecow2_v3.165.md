# Guardian Council — v3.165.0: in-place COW on the LIVE CR3 (the final page-table surgery)

Question: all COW so far targets a separate TEST CR3. The last gap is a fault on the guest's OWN page in the LIVE address space — walk the live firmware page tables, mark a page read-only, and COW it in place. How, safely?

## Architect
The forked child must fault on ITS OWN pages on the LIVE CR3, not a contrived test CR3. So: read the live CR3, walk PML4->PDPT->PD to the leaf for a target VA. The firmware (OVMF) identity-maps with 2MiB huge pages, so split that 2MiB into a 4KiB PT (512 entries), mark only the target 4KiB page read-only, repoint the live PD entry at the new PT. Keep the live CR3 active, write the page -> #PF on the live CR3 -> COW. Vote: live-CR3 walk + 2MiB split + in-place COW.

## Sentinel
This is the highest-risk change: modifying the LIVE page tables of the running system. Containment: the probe is gated (only livecow2 triggers it) so a triple-fault is bounded to that run — boot never calls it. Discipline: pick the target page from g_pf_pool (a 2MiB block of pure DATA, never code/stack) so splitting it cannot strand executing code; cli for the window; SAVE the old PD entry and restore it (back to the huge page) on return; save+restore the vec14 IDT descriptor and CR0. Also REPORT the leaf level so a 1GiB or 4KiB map yields an honest recon instead of unsafe surgery. Vote: YES — gated containment + data-only target + full save/restore.

## Scholar
A new dispatch mode 2 repoints the LIVE leaf PTE (g_pf_live_pte), not g_sub_pd: copy the faulting 4KiB page to a fresh frame, set the PTE to the copy with P|RW, invlpg. Assert: exactly one #PF (vec14) on the live CR3, the retried write landed (rb==sentinel), the copy holds the write AND preserved the original's other bytes, and the ORIGINAL page is unchanged (read it directly after restoring the huge page). FIRST RUN FOUND THE BUG: the target PT entry kept `base_flags` (copied from the writable huge page) which still had the RW bit -> no fault (vec=00). FIX: clear RW on the target entry `(base_flags|P)&~RW`. Then vec=14, COW fired. Vote: mode-2 live-PTE repoint + clear-RW fix.

## Engineer
Globals: g_pf_live_pte, g_pf_live_copy, g_split_pt[512] (4KiB-aligned BSS). The probe walks, splits, patches vec14 in-place (v3.164), sets CR0.WP, writes, restores everything. New ioctl 0x41570018 reports r + trap_vec + leaf_level; livecow2.c reports the marker (and the leaf level for diagnostics). Vote: one probe + one dispatch mode + one ioctl.

## Pathfinder
With this, EVERY mechanism a forked node child needs is host-verified: lazy per-region COW, sourcing node's real regions, the builder consuming them, live-IDT fault delivery, and now in-place COW on the live CR3 via real page-table surgery. The remaining work is purely lifecycle — running the actual forked child's CR3 under the handler with node's regions marked, a scheduling/process-management integration over fully-proven primitives. Vote: ship it, name it livecow2-17, state the lifecycle remainder.

## Verdict — UNANIMOUS
Ship `amni_sub_livecow2_probe` (marker `livecow2-17`): walk the LIVE CR3 to a data page's leaf, split the 2MiB huge page into a 4KiB PT, mark the target page read-only on the live CR3, patch vec14 in the live IDT, set CR0.WP, write the page -> #PF (vec14) on the live CR3 -> dispatch mode 2 COWs it (copy + repoint live PTE RW + invlpg) -> write lands in the copy, original unchanged; restore the PD entry + IDT + CR0. Reports the leaf level for safe recon. Gated behind ioctl 0x41570018 (contained risk — boot never triggers it); data-only target; full save/restore. Revert to backup on any break.
