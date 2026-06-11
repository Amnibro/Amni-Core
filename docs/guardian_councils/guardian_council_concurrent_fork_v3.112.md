# Guardian Council — v3.112.0: LIVE concurrent multi-process fork — the GUI gate is CRACKED

Question (the maintainer's GUI gate): make the parked `forkcow3` actually WORK — a real fork child running concurrently with the parent, memory-isolated, reaped. v3.111 proved every start-input valid; now implement the fork-style start + interleave.

## Architect
Four pieces, all gated `cow2:`: (1) `fork(57)` cow2 registers the child as a FORK-STYLE pend entry (new `forkstyle` flag + the dual child CR3 `fk_cr3` + `child_stack`/`ret_rip`/`flags`/`a0..a5`) and returns the child pid to the parent. (2) `lx_run_one` starts a forkstyle child with a fork-RETURN sequence (switch to `fk_cr3`; restore `a0..a5`→rdi/rsi/rdx/r10/r8/r9; `popfq`; `rax=0`; `rsp=child_stack`; `jmp ret_rip`) — staged through globals read %rip-relative to dodge register pressure, stack-clean (no stack touch between the CR3 switch and the rsp load). (3) `sched_yield(24)` drives the interleave (parent→`lx_run_one`, child→`lx_park`). (4) `wait4(61)` drives the still-parked child to its exit, then reaps. CR3 hygiene via a new `amni_longjmp_cr3` (switches CR3 as its FIRST instruction, before any stack access — re-entrant, stack-clean).

## Sentinel (the two preservation bugs found + fixed)
The first builds ran without crashing (huge — the dual-CR3 + fork-style start works) but `forkcow3-prog-BAD`: the parent's `pid` came back corrupted. Root cause = the global guest-register save area is NON-RE-ENTRANT across the interleave: (a) the LSTAR exit restores rdi..r9 from the GLOBAL `g_lx_a0..a5`, which the CHILD's syscalls overwrite → fixed by saving/restoring `g_lx_a0..a5`+`g_lx_nr` per-invocation in `lx_run_one` (alongside the existing guest_rsp/ret_rip/flags). (b) the LSTAR path never preserved the guest's callee-saved (rbx/rbp/r12-r15) — fine for a normal syscall (syscall0's C-ABI covers it) but the interleave's longjmp bypasses it → fixed by saving them to the guest stack below the call frame on entry, restoring on exit (re-entrant: offsets from `g_lx_guest_rsp`, distinct per parent/child stack). With BOTH fixes the CLEAN forkcow3 (no debug) passes — proving it's robust, not register-allocation luck.

## Scholar (the diagnostic trail)
Debug emits showed the progression: first `pg=1030`✓ (memory isolation works — child writes isolated) but `w=-10` (ECHILD: parent reached wait4 while the child was still parked) → fixed wait4-drive; then `w=2`✓`st=9`✓`pg=1030`✓ but `pid=0` (the register-preservation bug) → fixed via the a0..a5 + callee-saved per-context preservation. Adding an early `emit(pid)` masked the bug by changing allocation — a warning sign that a debug-dependent pass is NOT a real pass.

## Engineer
linuxabi.c: pend `+forkstyle,fk_cr3,fk_a0..a5`; case-57 cow2 registration; case-24 sched_yield drive; case-60 cow2 child-exit (zombie + `amni_longjmp_cr3` back to parent); case-61 wait4-drive; `lx_run_one` forkstyle start/resume + `a0..a5`/`nr` per-context save; `lx_park` forkstyle CR3-clean park; LSTAR entry/exit callee-saved preserve. exec.c/exec.h: `amni_longjmp_cr3`. ksubstrate.c: `amni_sub_fork2_cr3` (v3.111). All gated `g_lx_cowfork==2` / `forkstyle`.

## Pathfinder
This is THE gate the maintainer named: a real Linux process forks a child that runs CONCURRENTLY (interleaved via sched_yield), in its OWN memory (CR3-isolated: parent g_pg=1030, child=1003), and is reaped (status 9) — VERIFIED `forkcow3-prog-17 concurrent-isolated`. Browser, Claude Desktop (Electron), and Steam are all multi-process; this primitive is what makes them possible on Amni-Core. The LSTAR re-entrancy fix also hardens clone-thread register preservation generally.

## Decision
UNANIMOUS: ship LIVE concurrent fork. VERIFIED clean `forkcow3-prog-17 concurrent-isolated` + exit 0 (no debug). NO regression: node True/True, boot_smoke PASS, level-1 cow: forkcow True, claude --version 2.1.112, qreg ALL-REG-PASS. Gated `cow2:` (normal fork/vfork/cow:/clone byte-identical). Shipped v3.112.0.
