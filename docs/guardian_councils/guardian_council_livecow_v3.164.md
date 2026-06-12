# Guardian Council — v3.164.0: #PF-COW through the LIVE guest IDT (the live-execution bridge)

Question: every COW proof so far ran in a separate gated test CR3 with a throwaway IDT. A real fork needs the #PF-COW handler on the SAME IDT the guest/node uses. How to bridge to live execution safely?

## Architect
The gap is IDT integration: prior probes `lidt` to a throwaway `g_sub_idt`. A forked child faults on the LIVE IDT (the one node/timer/keyboard use). The bridge: patch ONLY the vec14 descriptor in the LIVE IDT in-place (save+restore that one 16-byte gate, no `lidt`), so the #PF routes through the running system's actual IDT. Drive the COW from a real LOOP (not hand-unrolled writes) to prove the handler survives arbitrary control flow. Vote: live-IDT vec14 patch + loop-driven COW.

## Sentinel
This touches the running guest's IDT — the highest-risk change yet. BUT it is fully gated (only the `livecow` test prog triggers the ioctl), so a triple-fault is contained to that probe run; boot never calls it, so boot_smoke/qreg stay green regardless. Discipline: read the live IDT base via `sidt`, save the 16-byte vec14 descriptor, install ours, and on return write the saved bytes back — NEVER leave a modified IDT. cli for the whole window so no other interrupt fires while our gate is live. Vote: YES — gated containment makes the real-IDT attempt safe to try; revert to a fallback if it faults.

## Scholar
The proof the live guest survives: the test prog prints `alive=17` AFTER the ioctl returns and exits 0 — the live IDT/CR0/CR3 were restored cleanly and the program kept executing past the COW window. Inside: trap_count==4 (the 4 loop writes), vec==14 via the LIVE IDT, handled==4, the loop counter reached 4 (kdone==4), and each page got its private COW copy with the original unchanged. Honest boundary: the RO pages live in a test CR3 (the guest's own pages aren't marked RO — that needs firmware page-table surgery, the remaining piece); only the fault DELIVERY goes through the live IDT. Vote: assert the four faults + loop-complete + alive, state the test-CR3 boundary.

## Engineer
Reuse the proven machinery: amni_sub_isr_pf + amni_sub_pf_dispatch (mode 1) + amni_sub_make_idt_gate + the noderegions builder pattern over g_pf_pool (4 RO windows). The only new mechanic is the in-place vec14 patch on the sidt'd live IDT (save old14, write our gate, restore old14) and the for-loop write. New ioctl 0x41570017; livecow.c (self-contained, no node prerun). Vote: smallest viable live-IDT step.

## Pathfinder
After this, every ingredient a forked node child needs is proven: lazy per-region COW, sourcing node's real regions, a builder that consumes them, and the handler running on the LIVE IDT under real control flow with the guest surviving. The remaining step is marking a LIVE guest's OWN pages RO (firmware page-table surgery / running the actual forked child's CR3 under the handler) — a lifecycle step on fully-proven mechanics. Vote: ship it, name it livecow-17, state the remaining surgery.

## Verdict — UNANIMOUS
Ship `amni_sub_livecow_probe` (marker `livecow-17`): patch ONLY vec14 in the LIVE guest IDT in-place (save+restore the descriptor, no lidt), set CR0.WP, CR3-switch to a test set with 4 RO pages, and drive 4 COW faults from a real for-LOOP through the live IDT; restore everything; the test prog prints `alive=17` and exits 0, proving the live guest survived. Gated behind ioctl 0x41570017 (contained risk — boot never triggers it). HONEST: RO pages are in a test CR3; only fault delivery uses the live IDT; marking the guest's own pages RO is the remaining surgery. Revert to backup on any break.
