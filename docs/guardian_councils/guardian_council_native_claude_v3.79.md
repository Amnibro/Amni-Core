# Guardian Council — v3.79.0: CR3-switching scheduler across a forked pair (the scheduler fork(57) needs)

v3.78 proved a child can RUN its own copied address space ONCE (one stub call each). Next: a SCHEDULER that interleaves a forked parent+child across many quanta, switching CR3 each quantum, and drives them to DIFFERENT final results from one fork snapshot. Plus factor out `amni_sub_dup_window` (copy parent→child + build child CR3) — the reusable helper real fork(57) will call. Two verified rungs.

## Architect
1. `amni_sub_dup_window(vbase, pp, cp)`: copy pp→cp (2MiB), `cow_build(g_win3_*, vbase, cp)`, return child CR3. Refactor `amni_sub_fork_probe` to USE it (no duplicate copy+cow_build). 2. `amni_sub_sched_fork_probe(vaddr, pp, cp)`: stub at pp+0, G=100 at pp+0x100000; build parent CR3 (g_win2); under parent CR3 run stub once (G→101, the pre-fork work); dup→child CR3 (snapshot G=101); a round-robin loop interleaving parent×3 + child×7, switching CR3 each quantum, each running the stub on ITS window; final parent G=104, child G=108 → DIFFERENT results from the same fork point.

## Sentinel
SAFEST: a gated `pgsched` shell cmd (like pgfork/pgcow), NOT in autorun/boot, NOT in any program/fork path. cli around the whole interleave; firmware CR3 restored at the end. The kernel caller code + stack are identity-mapped under both window CR3s (cow_build identity-maps everything except the 2MiB window) so call/ret/stack work across every CR3 switch — exactly as pgfork already proves. The stub is only CALLED while a window CR3 is active (vaddr maps to the code); reads of G also only under a window CR3. NO linux-fork-path change. Verify boot_smoke + qreg (riskiest area).

## Scholar
pgfork already runs a stub under a window CR3 and returns to the identity caller; this is that mechanism in a LOOP across two CR3s with per-quantum switching — literally a 2-process cooperative scheduler over isolated address spaces. Different parent/child iteration counts (3 vs 7) from one snapshot (101) → provably independent (104 vs 108): not just isolation, but sustained divergent execution under a scheduler.

## Engineer
1. ksubstrate.c: `amni_sub_dup_window` + refactor `amni_sub_fork_probe` to call it + `amni_sub_sched_fork_probe`. 2. ksubstrate.h decls. 3. efi_main.c gated `pgsched` cmd (efi_alloc 2×2MiB, call probe, print parent/child G + pgsched-ok-17). 4. qpgsched.ps1 runner + add pgsched to qreg. VERIFY pgsched-ok-17 + boot_smoke + qreg + pgfork still green.

## Pathfinder
This is the CR3-switching scheduler mechanism fork(57) needs — proven on a forked pair before wiring it into the linux path. NEXT (node_plan): real fork(57) = process table {pid,ppid,cr3,state,exit} populated by `amni_sub_dup_window` over the parent's program image + the linux cooperative scheduler swapping CR3 per process + wait4 reap → forkcow.c (fork→child writes a global+_exit, parent UNCHANGED) → forkexec.c (child execs /exectest at 0x200000). HONEST: scheduler-over-forked-pair PRIMITIVE verified; linux fork(57) wiring next.

## Verdict
MAJORITY: implement `amni_sub_dup_window` (reusable copy+child-CR3, refactor fork_probe onto it) + `amni_sub_sched_fork_probe` (Architect/Engineer), a CR3-switching cooperative scheduler over a forked pair reusing the pgfork execute-under-CR3 mechanism (Scholar), gated `pgsched` cmd fully isolated from program paths + firmware-CR3-restored (Sentinel), with linux fork(57) wiring scoped next (Pathfinder). HONEST: scheduler-over-forked-pair primitive only.
