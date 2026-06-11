# Guardian Council — v3.83.0: begin LIVE fork(57) wiring — additive g_lx_proc process table + pid allocator (host-tested), vfork path UNCHANGED

Every fork primitive is proven in gated probes (v3.77–v3.82). Now begin the LIVE integration into linuxabi.c — but the SAFEST possible first step: pure additive process-table infrastructure {pid,ppid,state,exit_status,cr3,entry-ctx} + allocator + helpers, host-unit-tested, NOT yet changing fork(57)'s behavior. Lays the real foundation without touching the working vfork path.

## Architect
`amni_lx_proc_t {pid,ppid,state,exit_status,cr3,entry_rip,entry_rsp}` + a 16-slot `g_lx_proc[]` table + helpers: `amni_linux_proc_reset`, `amni_linux_proc_alloc(ppid,cr3,rip,rsp)→pid` (reuses g_lx_pidctr), `amni_linux_proc_find(pid)→idx`, `amni_linux_proc_set_zombie(pid,status)`, `amni_linux_proc_reap(ppid,*status)→pid` (a zombie child of ppid → mark reaped), `amni_linux_proc_state(pid)`, `amni_linux_proc_count()`. state: 0=free,1=ready,2=running,3=zombie,4=reaped — the ready→running→zombie→reaped lifecycle wait4 maintains. PURE data-structure logic (no CR3/asm) → host-testable.

## Sentinel
SAFEST possible: ADDITIVE only — new statics + new functions, NOT called from fork(57)/clone/wait4 yet, so the existing vfork fast-path is byte-for-byte unchanged (forktest stays green). No CR3 switching, no asm, no boot path. The table is reset per run. Verify boot_smoke + qreg (must be identical) + the new host tests pass.

## Scholar
This is the real kernel bookkeeping fork/wait4 maintain: a pid-keyed table with parent links + exit status + a reap-by-ppid. Host unit tests in test_kernel.c (the 5399-suite) exercise the full lifecycle (alloc → child → zombie → reap → second-reap-fails) BEFORE any syscall path depends on it — so when fork(57) is wired next, the table logic is already verified. HONEST: infrastructure only; fork(57) still returns the vfork result this iteration.

## Engineer
1. linuxabi.c: amni_lx_proc_t + g_lx_proc[16] + the 7 helper fns. 2. linuxabi.h decls. 3. test_kernel.c: a test_fork_proc() with T() assertions on the lifecycle (added to the 5399 suite → count rises, all pass). VERIFY suite up + all-pass + boot_smoke + qreg unchanged.

## Pathfinder
The process table is the spine live fork(57) hangs on. NEXT (node_plan): wire syscall 57 to call amni_linux_proc_alloc + dup_into the calling program image into a child CR3 + the cooperative scheduler swaps to g_lx_proc[].cr3 + wait4 calls amni_linux_proc_reap — behind a gate, vfork default — verified by forkcow.c (fork→child writes a global+_exit, parent UNCHANGED). HONEST: additive table + allocator host-verified; live syscall-57 use next.

## Verdict
MAJORITY: implement the additive amni_lx_proc_t table + allocator + reap helpers in linuxabi.c with host unit tests in the 5399 suite (Architect/Engineer/Scholar), pure-additive with the vfork path untouched (Sentinel), live syscall-57 wiring scoped next (Pathfinder). HONEST: foundation only — fork(57) behavior unchanged this iteration.
