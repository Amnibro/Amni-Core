# Guardian Council — v3.93.0: the COMPLETE concurrent-COW-fork model — parent+child interleave with BOTH program AND stack regions isolated

v3.90 proved concurrent interleave (single window); v3.92 proved dual-region (program+stack) isolation (static). This iteration combines them into the COMPLETE behavior spec the live concurrent fork must produce: a parent and a COW child INTERLEAVE while BOTH their program window AND their stack window stay isolated, and the child is reaped. Gated probe. The live wiring is blocked on two real complications found this iteration (the guest stack is 4 KB-aligned/arbitrary-size so a 2 MB-page window CR3 can't cleanly remap it; sched_yield(24) currently no-ops) — both scoped precisely.

## Architect
`amni_sub_concur_dual_probe(vb1, vb2, pp1, pp2, cp1, cp2, …)`: build the parent CR3 (g_win2, cow_build2: vb1→pp1 program, vb2→pp2 stack) + child CR3 (g_win4, cow_build2: vb1→cp1, vb2→cp2); seed program-global G=50 at pp1, stack-global S=500 at pp2; copy pp1→cp1, pp2→cp2 (the COW snapshot); register the child in the amni_proc_t table; cooperatively interleave via amni_sub_coro_switch — the parent 3 turns (G+=10, S+=100), the child 3 turns (G+=1, S+=2), alternating, child marks zombie on its last turn. Verify parent (G=80,S=800), child (G=53,S=506) — BOTH regions diverged in isolation while interleaving — order PCPCPC, child reaped.

## Sentinel
SAFEST: a gated `concurdual` shell cmd (like concurfork), NOT in autorun/boot, NOT in any program/fork/scheduler path. cli around the interleave; firmware CR3 restored; reuses the proven cow_build2 + coro switch + g_proc. Does NOT touch the live scheduler (lx_run_one/lx_park) or fork path, so node/forktest are untouched. Verify boot_smoke + qreg.

## Scholar
This is the full behavioral spec: a concurrent COW child must interleave with its parent while every region it touches (code/data/bss in the program window AND locals/frames in the stack window) is physically isolated. Proving both regions stay isolated UNDER interleave (not just statically) is the complete model the live fork implements. HONEST: a kernel-side model, not a real guest; the live wiring has the two complications below.

## Engineer
1. ksubstrate.c: amni_sub_concur_dual_probe + two coroutine fns (reuse cow_build2 + g_win2/g_win4 + coro switch + g_proc). 2. ksubstrate.h decl. 3. efi_main.c gated `concurdual` cmd. 4. qconcurdual.ps1 + add to qreg. VERIFY concurdual-ok-17 + boot_smoke + qreg.

## Pathfinder
The complete model is proven. The live wiring's two real complications (now scoped in node_plan): (A) STACK MAPPING — the win_exec guest stack is alloc()'d 4 KB-aligned/arbitrary-size, but the window CR3 uses 2 MB pages; solution options: place the guest stack INSIDE the program 2 MB window (loader change, affects win_exec tests), OR add a 4 KB-granular page-table level to the child CR3 for the stack range. (B) SCHEDULER — sched_yield(24) currently `return 0` (no-op); make it (in cowfork mode) drive lx_run_one (parent→child) / lx_park (child→parent), with the optional CR3 in lx_run_one/lx_park (cr3==0 = clone path unchanged). Then fork(57) registers the child as a g_lx_pend entry → forkcow3.c concurrent. HONEST: complete model verified; the two live complications are the next focused work.

## Verdict
MAJORITY: implement amni_sub_concur_dual_probe (interleave + program+stack isolation together) and a gated `concurdual` cmd (Architect/Engineer/Scholar), fully isolated from the live scheduler/fork paths (Sentinel), with the two live complications (stack mapping + sched_yield) scoped precisely next (Pathfinder). HONEST: complete concurrent-fork model proven in a gated probe; live wiring blocked on stack-alignment + scheduler, scoped.
