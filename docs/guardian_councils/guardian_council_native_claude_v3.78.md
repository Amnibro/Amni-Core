# Guardian Council — v3.78.0: COW/CR3 fork — isolated EXECUTION (child runs its own copied address space)

v3.77 proved isolated DATA (2 CR3s, same vaddr→diff phys, write-isolation). Next: isolated EXECUTION — a child program RUNS under its own copied address space (child CR3) and diverges from the parent. The last primitive before wiring fork(57). Mirrors amni_sub_run_window_probe (pgrun: runs a stub under a window CR3).

## Architect
amni_sub_fork_probe(vaddr, pp, cp): place a stub (mov eax,[rcx]; add eax,1; mov [rcx],eax; ret — increments the int at rcx) at pp+0 + a global G=1 at pp+0x100000. Build parent CR3 (g_win2 maps vaddr→pp). Under parent CR3 call the stub at vaddr with rcx=vaddr+0x100000 → G_parent 1→2, returns 2. Copy pp→cp (fork snapshot — child G=2). Build child CR3 (g_win3 — ADD a 3rd page-table set so parent+child coexist) maps vaddr→cp. Under child CR3 call the stub → G_child 2→3, returns 3. Under parent CR3 read G → still 2 (child's run ISOLATED). Restore firmware CR3. Return 1 iff parent-ret==2 && child-ret==3 && parent-final==2.

## Sentinel
SAFEST: a gated `pgfork` shell cmd (like pgcow/pgrun), NOT in autorun/boot, NOT in any program/fork path → zero risk to working binaries. cli around CR3 switches; firmware CR3 always restored. The kernel caller code + stack are identity-mapped under the window CR3 (cow_build identity-maps everything except the 2MiB window) so call/ret/stack work — exactly as pgrun already does. NO linux-fork-path change. Verify boot_smoke + qreg after the build (riskiest area).

## Scholar
pgrun (amni_sub_run_window_probe) already executes a stub at a window vaddr under a window CR3 and returns to the identity-mapped caller — this reuses that exact mechanism, twice, across two CR3s with a copy between. The stub uses Win64 ABI (rcx=arg). Executing at vaddr needs the page executable (no NX) — pgrun proves it works. This is the literal "child runs its own copied program" of fork.

## Engineer
1. ksubstrate.c: g_win3_* set + amni_sub_fork_probe (stub+G, parent run, copy, child run, isolation check) + decl. 2. efi_main.c: `pgfork` cmd (efi_alloc 2×2MiB-aligned phys, call probe, print parent/child G + pgfork-ok-17). 3. qpgfork.ps1 runner. VERIFY isolation + boot_smoke + qreg.

## Pathfinder
Ship the verified isolated-EXECUTION primitive = the last piece before real fork(57). NEXT (scope node_plan): fork(57) = process table {pid,cr3,...} + amni_sub_dup_window the parent's program image + a CR3-switching cooperative scheduler + wait4 → forkcow.c → forkexec.c. HONEST: execution-isolation primitive verified; fork-path wiring next.

## Verdict
MAJORITY: implement amni_sub_fork_probe (stub run under parent CR3, copy, run under child CR3, verify isolation) + a gated `pgfork` cmd (Architect/Engineer), reusing the pgrun execute-under-CR3 mechanism (Scholar), fully isolated from program paths + firmware-CR3-restored (Sentinel), with fork(57) wiring scoped next (Pathfinder). HONEST: primitive only.
