# Guardian Council — v3.87.0: the RUNTIME SWAP — a real Linux ET_EXEC's fork() takes the COW path (gated to /forkcow), child isolated, PARENT UNCHANGED

v3.85 proved the COW-fork blueprint in a gated probe. Next: the real thing — a staged ET_EXEC `forkcow.c` that calls `fork()`, and the LIVE fork(57) gives it a real isolated COW child (its own CR3), child writes a global, _exit, parent's global UNCHANGED. Gated STRICTLY to the /forkcow program name so the DEFAULT fork stays vfork (forktest green).

## Architect
ET_EXEC programs run under a window CR3 (lx_window_alloc → amni_sub_map_window maps 0x200000→efi_alloc'd phys, runs under g_sub). Capture that phys via `amni_linux_set_win_phys(vbase, phys)`. The linux command auto-arms COW ONLY when largv[0] contains "forkcow": efi_alloc a child_phys + `amni_linux_set_cowfork(1, child_phys)`. fork(57) when cowfork-armed: save the current CR3 (parent window CR3), `amni_sub_dup_window(vbase, win_phys, child_phys)` → child CR3 (g_win3, snapshot of the program image), register it in g_lx_proc, set cow_active, switch CR3 to the child → fork returns 0 under the CHILD address space. exit(60) when cow_active: switch CR3 back to the parent, clear cow_active, then the existing vfork transform. The syscall-return is a flat jmpq (no iret), so switching CR3 in dispatch carries into the guest resume (as every pg-probe proves).

## Sentinel
GATED to the /forkcow program name → forktest/node/busybox/rg all keep the EXACT vfork fast-path (cowfork never armed for them). The new fork(57)/exit(60) blocks are wrapped in `if(g_lx_cowfork...)` / `if(g_lx_cow_active)` so the gate-OFF path is byte-identical. The kernel + stack are identity-mapped under the child CR3 (cow_build), so syscalls + return work (pgexec/forkcow prove it). Firmware/parent CR3 restored on exit. Blast radius: only `linux /forkcow` runs the COW path; if it faults, boot_smoke + all other qreg checks (gate off) still pass. Verify forktest green FIRST.

## Scholar
This is the payoff: a REAL Linux program's `fork()` produces a genuinely isolated child — the child runs the copied program under its own CR3, mutates its own .bss, and the parent's memory is untouched. forkcow.c is the discriminator: under vfork the child's global write leaks to the parent (shared); under COW the parent's global stays put (isolated). The token reports which path ran. HONEST: gated to one program; generalizing to all forks + a CR3-switching scheduler for concurrent children is the follow-on.

## Engineer
1. programs/forkcow.c (ET_EXEC like forktest): fork → child sets g=99 + _exit(7); parent wait4 + checks g (isolated vs shared) + status → prints forkcow-prog-17 isolated/shared. 2. linuxabi.c: cowfork gate state + amni_linux_set_cowfork/set_win_phys + the gated fork(57)/exit(60) CR3 swaps (include ksubstrate.h). 3. efi_main.c: lx_window_alloc → set_win_phys; linux cmd auto-arms COW for /forkcow. 4. programs/build.sh + build_all staging + qforkcowrun.ps1 + qreg. 5. run_tests.sh: link ksubstrate.c into test_linuxabi. VERIFY forkcow-prog-17 isolated + forktest green + boot_smoke + qreg.

## Pathfinder
A real fork() now yields an isolated child (gated). NEXT (node_plan): generalize beyond /forkcow (env/clone-flags), a CR3-switching cooperative scheduler so parent+child run CONCURRENTLY (not vfork-serial), and COW-on-write page faults instead of eager full-window copy → then a multi-process program (compositor + client). HONEST: gated single-program COW fork verified; concurrency + generalization next.

## Verdict
MAJORITY: ship forkcow.c + the gated runtime COW fork (fork(57) dup_into a child CR3 + switch, exit(60) switch back), strictly armed only for /forkcow so the default vfork path is byte-unchanged (Sentinel), verified by forkcow-prog-17 isolated + forktest green (Engineer/Scholar), with concurrency + generalization scoped next (Pathfinder). HONEST: real fork()→isolated child, gated to one program, vfork-serial; default fork unchanged.
