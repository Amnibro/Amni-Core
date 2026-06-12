# Guardian Council — v3.166.0: two-CR3 parent/child COW isolation (the fork-isolation essence)

Question: all mechanisms are proven; the culminating step is a forked child COWing its own pages with the parent unaffected. The full scheduler-interleaved cow2 fork + #PF is very intricate and the cow2 path is the crown jewel. What is the safe, honest rung?

## Architect
The essence of a COW fork is isolation: parent and child share a page; the child's write produces a PRIVATE copy while the parent's page is untouched. Prove exactly that across two real CR3s: a child page-table set maps a shared page READ-ONLY; the parent (the live firmware CR3, which identity-maps the page RW) holds the original. The child writes -> #PF -> COW into a copy; switch back to the parent CR3 and read the shared page -> unchanged. Vote: two-CR3 isolation proof (parent = firmware CR3, child = built set).

## Sentinel
The full cow2-fork + #PF interleave (handler staying installed across sched_yield, the child's fk_cr3 mapping the RO page + handler frames) is genuinely intricate and the cow2 path is the CROWN JEWEL — destabilizing it risks node/boot. This rung touches NEITHER the cow2 fork path NOR any existing path: it is a self-contained gated probe (new ioctl) that builds its own child CR3, switches, COWs, and restores the firmware CR3 + test IDT + CR0. g_lx_cowfork paths stay byte-identical. Vote: YES — the isolation proof without touching the fork machinery is the safe, honest step.

## Scholar
The decisive assertions: exactly one #PF (vec14) on the child CR3; the child read its written value (cread==Vc); the COPY holds Vc AND preserved the shared page's other bytes; and — the new isolation assertion — after switching back to the parent CR3, the parent's shared page reads its ORIGINAL value (pread==V0), and the original physical page is unchanged. That pread==V0 is the proof the child's write did NOT touch the parent. Vote: assert cread==Vc + pread==V0 + copy/orig integrity.

## Engineer
Reuse the proven builder (mode-1 COW over g_pf_pool) + test IDT (lidt to g_sub_idt, save/restore) — lower risk than the live-IDT path for an isolation proof. The child set maps cva->orig RO; switch CR3 to the child; write; switch back to the saved firmware CR3; read orig (identity). New ioctl 0x41570019; forkcowlazy.c self-contained. Vote: one probe + one ioctl, test-IDT for safety.

## Pathfinder
This demonstrates parent/child COW isolation — the property a forked node child must have — across two genuine CR3s. The honest remainder is the lifecycle: making the child a SCHEDULED cow2 process (its own fk_cr3, sched_yield interleave) with the #PF gate live across its slices, so the isolation happens during real concurrent execution. That is a scheduling integration over this now-proven isolation. Vote: ship it, name it forkcowlazy-17, state the scheduled-fork remainder.

## Verdict — UNANIMOUS
Ship `amni_sub_forkcowlazy_probe` (marker `forkcowlazy-17`): a shared page mapped READ-ONLY in a built child CR3 and RW in the parent (firmware) CR3; switch to the child, write -> #PF -> COW into a private copy (child sees its write); switch back to the parent CR3 and verify the shared page is UNCHANGED (true fork isolation via lazy COW). Gated behind ioctl 0x41570019; touches no existing/fork path; firmware CR3 + test IDT + CR0 saved/restored. HONEST: this is two-CR3 isolation (parent = firmware CR3), not yet the scheduler-interleaved cow2 fork. Revert to backup on any break.
