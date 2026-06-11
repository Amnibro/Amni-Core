# Guardian Council — v3.113.0: concurrent fork SCALES — two children, two CR3s, both isolated + reaped

Question: v3.112 proved ONE concurrent fork child. Real multi-process apps (browser/Electron/Steam) spawn MANY processes. Does the pend-table + per-child-CR3 model generalize beyond one child?

## Architect
Two single-child assumptions blocked it: (1) the `case 57` cow2 gate was `!g_lx_cow2_live` — true only for the FIRST fork, so a 2nd fork fell through to vfork; (2) `amni_sub_fork2_cr3` always built into the SINGLE `g_win3` table set, so a 2nd child's `cow_build2` would overwrite the 1st child's page tables. Fix: a per-fork counter `g_lx_cow2_n` (gate `< 2`); a per-child phys window from a pool (`prog = base + n*0x400000`, `stack = base + 0x200000 + n*0x400000`); and `amni_sub_fork2_cr3n(idx,...)` selecting `g_win3` (idx 0) or `g_win4` (idx 1). The cow2 pool alloc grows 0x600000 → 0xA00000 (2×[prog|stack]).

## Sentinel
Bounded at 2 children = the 2 spare page-table sets the substrate pre-allocates (g_win3, g_win4). The per-child pool windows are disjoint 2 MiB regions, so the two children's program+stack copies never alias. wait4 reaps one zombie at a time (the drive loop stops at the first zombie), so two sequential `wait4(-1)` calls reap both children with distinct pids. All gated `g_lx_cowfork==2` — normal fork/vfork/cow:/clone untouched. N>2 needs DYNAMIC page-table allocation (a clean follow-up); honestly scoped, not faked.

## Scholar
The probe `linux cow2:/forkcow3b`: parent forks child A (status 5) + child B (status 6), does its own `g_pg+=100`, then `wait4(-1)` twice. Two distinct `[F2reg cr3=...]` registrations (cr3 7dacf000 = g_win3, 7dad0000 = g_win4 — DIFFERENT CR3s). Result `forkcow3b-2kids-17 both-concurrent-isolated`: both children reaped with distinct pids (2,3), statuses 5+6=11, and the parent's `g_pg=1100` (isolated from both children's 1002 copies). First try — the v3.112 fork-style start + re-entrant register preservation already generalized.

## Engineer
ksubstrate.c: `amni_sub_fork2_cr3n(idx,...)` (g_win3/g_win4 select) + `amni_sub_fork2_cr3` wraps it (idx 0). linuxabi.c: `g_lx_cow2_n` counter, per-child pool windows in case 57, gate `<2`, reset on run-start + set_cowfork2. efi_main.c: cow2 pool alloc 0xA00000. forkcow3b.c + build.sh + build_all.sh staging + qforkcow3b.ps1.

## Pathfinder
Multi-process = MANY processes; v3.112 proved one, v3.113 proves they generalize — two real processes running concurrently, each in its own address space, both reaped. That's the shape of a desktop session (a compositor + apps, or a browser's process-per-tab). Next rungs: dynamic page-table allocation (N>2), then concurrent fork+EXEC (a child running a DIFFERENT program — the shell→app launch).

## Decision
UNANIMOUS: ship the 2-children scale-up. VERIFIED `forkcow3b-2kids-17 both-concurrent-isolated` (two CR3s, both isolated + reaped). NO regression: 1-child concurrent fork still True, node True/True, boot_smoke PASS, qreg ALL-REG-PASS. Gated `cow2:`. Shipped v3.113.0. Honest bound: 2 children (the 2 spare table sets); N>2 = dynamic page tables, next.
