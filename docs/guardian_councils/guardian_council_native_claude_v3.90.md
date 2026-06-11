# Guardian Council — v3.90.0: the concurrent-COW-fork scheduling MODEL (gated) — a COW child + parent INTERLEAVE in their own address spaces, child reaped

v3.89 proved the full-context coroutine switch (CR3+regs). Next: assemble the CONCURRENT-fork scheduling model — a parent and a COW child of it INTERLEAVE (both make progress, not vfork-serial), each diverging in its OWN isolated memory from the fork snapshot, and the child is reaped via the process table. Proven in a gated probe; the live guest integration (touching the shared syscall-entry/scheduler used by node) is scoped next.

## Architect
`amni_sub_concur_fork_probe(vaddr, ppP, ppC, *gP, *gC, *order, *olen, *reaped)`: seed parent global `G=50` at ppP; `dup_into` ppC (the COW child snapshot, G=50); build parent CR3 (g_win2: vaddr→ppP) + child CR3 (g_win3: vaddr→ppC); register the child in the amni_proc_t table (pid2,ppid1,ready,cr3=childCR3); seed two coroutine stacks; cooperatively interleave via amni_sub_coro_switch — parent does 3 turns (G+=10 → 60,70,80) yielding to child between, child does 3 turns (G+=1 → 51,52,53) yielding to parent, on its last turn the child records its G as exit_status + marks itself ZOMBIE in the table. Back in main: reap the child (status 53), verify gP==80, gC==53 (diverged concurrently from the same COW snapshot, memory-isolated), order=="PCPCPC", reaped==53.

## Sentinel
SAFEST: a gated `concurfork` shell cmd (like coro/pgsched), NOT in autorun/boot, NOT in any program/fork path, and CRUCIALLY does NOT touch amni_linux_syscall_entry or lx_run_one/lx_park (the scheduler node's threads use). cli around the interleave; firmware CR3 restored; reuses the v3.89 coro switch + dup_into + the amni_proc_t table — all proven. Verify boot_smoke + qreg (incl. node threads green).

## Scholar
This is the integration of every concurrency piece: COW snapshot (dup_into) + interleaved execution in separate address spaces (coro switch) + process-table reap. The parent and child diverge to 80 vs 53 from a shared start of 50 while running ALTERNATELY (PCPCPC) — that is exactly the runtime behavior of a real concurrent fork, modeled and verified before the risky live wiring. HONEST: a kernel-side model, not yet a real guest yielding at sched_yield.

## Engineer
1. ksubstrate.c: amni_sub_concur_fork_probe + two coroutine fns (reuse g_coro_rsp/cr3 + coro switch + dup_into + g_proc). 2. ksubstrate.h decl. 3. efi_main.c gated `concurfork` cmd (efi_alloc 2×2MiB, print gP/gC/order/reaped + concurfork-ok-17). 4. qconcurfork.ps1 + add to qreg. VERIFY concurfork-ok-17 + boot_smoke + qreg.

## Pathfinder
The concurrent-fork model is proven. NEXT (node_plan, the precise live plan now that the scheduler is understood): extend g_lx_pend with an optional cr3 (0=no switch → clone/thread path byte-unchanged); in cowfork mode register the COW child as a fork-style pend entry (the pend-start asm already sets rax=0 — perfect for fork's child) with its childCR3; switch CR3 on enter in lx_run_one and back in lx_park; ensure the child's stack lies inside the dup'd window so it is isolated; fork(57) returns the child pid to the parent and the child runs when the parent sched_yields/waits → forkcow3.c parent+child interleave for real. HONEST: model verified in isolation; live syscall-entry/scheduler wiring is the next, carefully-gated step.

## Verdict
MAJORITY: implement amni_sub_concur_fork_probe (COW dup + interleaved divergence + table reap) and a gated `concurfork` cmd (Architect/Engineer/Scholar), reusing proven primitives and NOT touching the shared syscall-entry/scheduler (Sentinel), with the now-precise live g_lx_pend+CR3 plan scoped next (Pathfinder). HONEST: concurrent-fork scheduling model verified in isolation; live guest yield integration next.
