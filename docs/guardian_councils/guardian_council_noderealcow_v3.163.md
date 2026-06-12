# Guardian Council — v3.163.0: wire sourcing -> builder (a child set from node's REAL extents under the #PF-COW handler)

Question: both node-fork halves are proven (COW policy v3.157-160; sourcing v3.161-162). How to WIRE them — build a child page-table set from node's REAL sourced extents and run it under the #PF-COW handler — safely?

## Architect
The keystone is connecting sourcing to the builder. The child set must use node's ACTUAL recorded addresses, not a synthetic list. Map a slice of node's REAL image region (g_bm_img_base) read-only+shareable so the child can SHARE node's real code, and a heap region read-only->COW. Run a child that reads the image (0 faults, shared) and writes the heap (fault->private copy). Vote: build the child set from g_bm_*/g_mm_*.

## Sentinel
Safety boundary: node's image phys still holds node's bytes after exit and a READ-ONLY mapping of it is safe (no write, no free). But WRITING node's live/freed heap phys could corrupt memory. So: the IMAGE region maps node's REAL phys (read-only, the child reads it); the HEAP region is POOL-backed (the child's COW copies land in g_pf_pool), sized/driven by node's real heap extent. State that split plainly — do not imply we wrote node's live frames. The probe saves/restores IDT/CR3/CR0. Vote: real image (RO share) + pool-backed COW heap, honest split.

## Scholar
The decisive proof the child SHARES node's real image: capture a direct kernel read kref=*(g_bm_img_base) before the CR3 switch, then have the child read the same address through its RO image window (ciref); assert ciref==kref AND the image PTE still points at node's phys (base_al, never copied) AND the image read generated ZERO faults. For the heap: writes fault -> private pool copies, originals unchanged. trap_count==2 (only heap writes) confirms the image stayed shared. Vote: ciref==kref + image-PTE-unchanged + heap COW.

## Engineer
Expose the sourced globals via a getter `amni_efi_get_sourced(ib,isz,stk,mlo,mhi)` (efi_syscalls.c), called from a new ksubstrate probe `amni_sub_noderealcow_probe`. The probe aligns g_bm_img_base down to 2MiB, maps that huge page RO at a child VA (image), maps 2 pool heap pages RO->COW, installs the #PF gate, CR3-switches, reads the image at the right offset + writes 2 heap pages, restores, verifies. Return -3 if node hasn't run (g_bm_img_base==0). New ioctl 0x41570016; noderealcow.c runs after node. Vote: getter + one probe + one ioctl.

## Pathfinder
After this, the full chain is demonstrated end-to-end: the kernel sources node's real regions (v3.161-162), the builder consumes them, and a child runs under the #PF-COW handler SHARING node's real image and COWing heap on write. The honest remainder is running a LIVE forked node child (its own thread/CR3) under this handler with all regions wired — a scheduling+lifecycle integration on top of this proven mechanism. Vote: ship it, name it noderealcow-17, state the live-fork remainder.

## Verdict — UNANIMOUS
Ship `amni_sub_noderealcow_probe` (marker `noderealcow-17`): a child page-table set built from node's REAL sourced extents — node's actual image phys mapped RO-shared (the child reads node's real bytes, ciref==kref, 0 faults, PTE never copied) + pool-backed heap pages RO->COW driven by node's real heap numbers (the child writes them -> private copies, originals unchanged) — run under the #PF-COW handler with exactly 2 faults (heap writes only). Gated behind ioctl 0x41570016; boot/node/cow2 byte-unchanged; IDT/CR3/CR0 saved+restored. HONEST: image = node's real phys (RO share); heap = pool copies (writing node's live heap is unsafe). Revert to backup on any break.
