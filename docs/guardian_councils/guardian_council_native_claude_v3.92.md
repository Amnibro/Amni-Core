# Guardian Council — v3.92.0: dual-region COW isolation (program window + stack window in one child CR3) — the prerequisite for concurrent fork

v3.91 found the blocker: the win_exec guest stack lives OUTSIDE the 0x200000 program window, so it is identity-shared between parent/child CR3s — fine for vfork-serial COW, fatal for concurrency. The fix the live concurrent fork needs: the child CR3 must COW-isolate the STACK region TOO (at the same vaddr, a copied phys), in addition to the program window. Every prior probe isolates only ONE window. This iteration proves a child CR3 can isolate TWO regions simultaneously — the exact mapping concurrent fork requires. Gated probe; the live scheduler wiring stays the next dedicated step.

## Architect
`cow_build2(pml4,pdpt,pd, vb1,pb1, vb2,pb2)` — like cow_build but maps TWO 2 MiB windows (vb1→pb1 the program, vb2→pb2 the stack), identity elsewhere. `amni_sub_dual_cow_probe(vb1, vb2, pp1, pp2, cp1, cp2, …)`: build the parent CR3 (g_win2: vb1→pp1, vb2→pp2) + child CR3 (g_win3: vb1→cp1, vb2→cp2); write markers A1,A2 to both parent windows; copy pp1→cp1 and pp2→cp2 (the COW snapshot of program+stack); under the CHILD CR3 read both (==A1,A2 — copy faithful) then write B1,B2; under the PARENT CR3 re-read both → still A1,A2 (BOTH regions isolated). Restore firmware CR3.

## Sentinel
SAFEST: a gated `dualcow` shell cmd (like pgcow), NOT in autorun/boot, NOT in any program/fork/scheduler path. cli around the CR3 switches; firmware CR3 restored. cow_build2 is a pure page-table builder (a 2-window generalization of the proven cow_build); both vaddrs < 16 GiB (the pd[16] coverage). NO change to the live fork or scheduler. Verify boot_smoke + qreg.

## Scholar
Concurrent fork requires the child to run at the SAME virtual addresses as the parent (program + stack) but on isolated PHYSICAL copies via its CR3 — that is how real COW fork keeps a concurrent child from corrupting the parent's stack. Proving a single CR3 isolates BOTH the program window and a separate stack window is the precise missing mechanism (prior probes only did one window). HONEST: this proves the mapping; wiring it into the live fork + scheduler is next.

## Engineer
1. ksubstrate.c: cow_build2 + amni_sub_dual_cow_probe (reuse amni_sub_pte + g_win2/g_win3). 2. ksubstrate.h decl. 3. efi_main.c gated `dualcow` cmd (efi_alloc 4×2MiB, two parent + two child windows, call probe, print + concurstack-ok-17). 4. qdualcow.ps1 + add to qreg. VERIFY concurstack-ok-17 + boot_smoke + qreg.

## Pathfinder
Dual-region COW is the prerequisite. NEXT (node_plan): the live concurrent fork — at fork(57) in cowfork mode, build the child CR3 with cow_build2 (program window → copied program phys, stack region → copied stack phys), copy both, register the child as a g_lx_pend entry {childCR3, child runs at the same rsp/rip}, extend lx_run_one/lx_park with the optional CR3 (0 = clone path unchanged), sched_yield interleaves → forkcow3.c concurrent. HONEST: dual-region isolation proven; the live g_lx_pend+dual-window-CR3+scheduler wiring is the next dedicated step.

## Verdict
MAJORITY: implement cow_build2 + amni_sub_dual_cow_probe (a child CR3 isolating program + stack windows at once) and a gated `dualcow` cmd (Architect/Engineer/Scholar), fully isolated from the live paths + firmware-CR3-restored (Sentinel), live scheduler wiring scoped next (Pathfinder). HONEST: dual-region COW isolation proven in a gated probe; concurrent live fork not yet wired.
