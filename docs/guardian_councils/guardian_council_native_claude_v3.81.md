# Guardian Council — v3.81.0: the fork(57) machinery — a real process table + CR3-switching scheduler + wait4 reap (gated)

v3.79 ran a hardcoded 2-way interleave. Next: a REAL process table {pid,ppid,state,exit_status,cr3} driven by a table scheduler with state transitions (ready→zombie→reaped) and a wait4-style reap — the actual lifecycle fork(57) needs, proven in a GATED probe before wiring it into syscall 57.

## Architect
`amni_sub_proc_probe(vaddr, pp, cp, *po, *co, *ro)`: stub + G=100 at pp; build the parent CR3 (g_win2 vaddr→pp); `amni_sub_dup_window`→child CR3 (g_win3, snapshot G=100). Populate a 4-slot process table: proc[0]={pid1,ppid0,ready,remaining3,cr3=parent}, proc[1]={pid2,ppid1,ready,remaining7,cr3=child}. Table scheduler: round-robin over ready procs; each quantum switch to proc.cr3, run the stub once (increment ITS G), remaining--; when remaining hits 0 read exit_status=G and set state=zombie. After all zombie, wait4-reap: a zombie whose ppid==1 → collect its exit_status, set state=reaped. Verify parent exit_status=103, child=107, reaped=107.

## Sentinel
SAFEST: a gated `pgproc` shell cmd (like pgsched/pgfork), NOT in autorun/boot, NOT in any program/fork path, NOT touching syscall 57 → zero risk to working binaries/forktest. cli around the whole schedule+reap; firmware CR3 restored at the end; caller+stack identity-mapped under both window CR3s (call/ret/stack work across switches — pgsched proves it); the stub only runs while a window CR3 is live. This is the fork(57) machinery in a probe, NOT the linux fork path. Verify boot_smoke + qreg (riskiest area).

## Scholar
v3.79 proved a CR3-switching scheduler over a fixed pair. This generalizes it to a TABLE: pid/ppid/state/exit_status are the real kernel bookkeeping fork/wait4 maintain. State transitions ready→running→zombie→reaped + a parent reaping a child's exit_status by ppid = the precise semantics of `fork()`+`_exit()`+`wait4()`. Distinct iteration counts (3 vs 7) → distinct exit codes (103 vs 107) prove the two processes ran isolated to completion.

## Engineer
1. ksubstrate.c: `amni_proc_t` struct + a 4-slot table + `amni_sub_proc_probe` (reuses cow_build + amni_sub_dup_window + the run-stub-under-CR3 mechanism). 2. ksubstrate.h decl. 3. efi_main.c gated `pgproc` cmd (efi_alloc 2×2MiB, call probe, print parent/child/reaped exit + pgproc-ok-17). 4. qpgproc.ps1 runner + add pgproc to qreg. VERIFY pgproc-ok-17 + boot_smoke + qreg (pgsched/pgfork still green).

## Pathfinder
This is the process-table + scheduler + reap loop fork(57) needs — proven end-to-end in a gated probe. NEXT (node_plan): wire it into linux syscall 57 — on fork, allocate a real pid, dup_window the calling process's program image into a child CR3, add a process-table entry, and have the linux cooperative scheduler swap CR3 per process + wait4 reap → forkcow.c (fork→child writes a global+_exit, parent UNCHANGED) → forkexec.c (child execs /exectest at 0x200000). Keep the existing vfork fast-path working. HONEST: fork(57) machinery proven in a gated probe; live syscall-57 integration next.

## Verdict
MAJORITY: implement `amni_sub_proc_probe` (a real process table + table scheduler with ready→zombie→reaped transitions + wait4 reap, reusing dup_window + run-under-CR3) and a gated `pgproc` cmd (Architect/Engineer/Scholar), fully isolated from the linux fork path + firmware-CR3-restored (Sentinel), with live syscall-57 integration scoped next (Pathfinder). HONEST: fork(57) machinery in a gated probe only.
