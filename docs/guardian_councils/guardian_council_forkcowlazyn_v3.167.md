# Guardian Council — v3.167.0: multi-page SELECTIVE fork COW isolation (the realistic fork shape)

Question: the full scheduled cow2 + #PF integration requires editing the crown-jewel scheduler to toggle the #PF gate per child time-slice — too invasive to gate cleanly. What is the strongest safe rung?

## Architect
v3.166 proved single-page parent/child isolation. The realistic fork shape is SELECTIVE: a child writes only some of its shared pages, the rest stay shared, and the parent's pages are ALL untouched. Combine v3.159 selectivity with v3.166 isolation over N pages: 4 shared pages read-only in the child CR3; the child writes 2 and reads 2; exactly 2 faults; the 2 written get private copies; the 2 read stay shared; the parent's 4 pages are all unchanged. Vote: multi-page selective fork isolation.

## Sentinel
The scheduled cow2 + #PF (A) is the deepest, riskiest rung — the handler must survive sched_yield/park/resume and the IDT must stay installed only while the child is on-CPU, which means patching the live IDT per child-slice inside lx_run_one/lx_park (the crown jewel). That cannot be cleanly gated without editing shared scheduler code; a mistake costs the whole cow2 fork (node depends on it). This rung touches NEITHER the scheduler NOR any existing path — a self-contained gated probe with its own child CR3, firmware-CR3 parent, test IDT, all saved/restored. Vote: YES — the selective isolation proof without scheduler surgery is the safe, honest step; document why (A) is deferred.

## Scholar
The decisive assertions: trap_count == 2 (only the written pages faulted — the selectivity proof); for each WRITTEN page the child saw its write, the copy holds it, and the child PTE points off the parent; for each UNWRITTEN page the child read the parent's value (shared read-through) and its PTE still points at the parent's phys (never copied); and for ALL 4 pages, after switching back to the parent CR3, the parent's page reads its original value and the original phys is unchanged. The fault count being exactly the written-page count is the lazy proof; the all-parent-unchanged check is the isolation proof. Vote: assert selectivity + per-page private/shared + all-parent-unchanged.

## Engineer
Reuse the v3.166 builder + mode-1 COW (copy_base=4 so the 4 originals occupy frames 0-3, copies from frame 4) + test IDT. The probe writes pages 0,2 and reads 1,3, switches CR3 child<->parent (firmware), and verifies. New ioctl 0x4157001A; forkcowlazyn.c self-contained. Vote: one probe + one ioctl.

## Pathfinder
This demonstrates the exact lazy-COW fork behavior over multiple pages — copy only the written pages, share the rest, parent fully unaffected — which is what a forked node child does on its heap. The honest remainder is the scheduled lifecycle: the same isolation but with the child as a real cow2 process whose writes fault during genuine concurrent time-slices, requiring the #PF gate to toggle inside the scheduler. Vote: ship it, name it forkcowlazyn-17, state the scheduled-fork remainder + its precise blocker (per-slice IDT gating inside the crown-jewel scheduler).

## Verdict — UNANIMOUS
Ship `amni_sub_forkcowlazyn_probe` (marker `forkcowlazyn-17`): 4 shared pages read-only in a built CHILD CR3 + RW in the PARENT (firmware) CR3; the child writes 2 and reads 2; verify exactly 2 faults, the 2 written pages private (parent unchanged), the 2 read pages shared (parent value, never copied), and ALL 4 parent pages unchanged after switching back. Gated behind ioctl 0x4157001A; touches no existing/scheduler path. HONEST: the SCHEDULED cow2 + #PF (the child as a real time-sliced process) is deferred — it needs per-slice live-IDT gating inside lx_run_one/lx_park (the crown jewel), too invasive to gate cleanly this iteration. Revert to backup on any break.
