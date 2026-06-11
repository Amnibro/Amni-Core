# Guardian Council — v3.84.0: LIVE fork(57) wiring — the real syscall path drives the g_lx_proc table (vfork returns unchanged)

v3.83 added the process table as pure host-tested infrastructure. Next: the first BEHAVIORAL slice — make the live fork(57)/exit(60)/wait4(61) dispatch path POPULATE + REAP the table, observationally, so the existing vfork return semantics stay byte-identical (forktest green). The safest possible behavioral step before any address-space copy.

## Architect
fork(57/58): mint the child pid via amni_linux_proc_alloc(ppid=1,…) instead of bare ++g_lx_pidctr, so the table entry and g_lx_vf_cpid SHARE the same pid (first child still 2). exit(60) vfork-pending path: amni_linux_proc_set_zombie(child,status). wait4(61): amni_linux_proc_reap(1,0). Reset the table at both per-run reset sites. RETURN VALUES untouched — the vfork machinery still drives them; the table is a parallel side-effect.

## Sentinel
SAFEST behavioral move: side-effects layered on the UNCHANGED vfork flow. fork still returns 0, exit still transforms to the parent's fork-return with the same cpid, wait4 still returns the same zombie pid+status. No CR3, no dup_into, no scheduler swap, no boot path. clone(56) is a DIFFERENT case (node threads) so node is unaffected. Verify forktest green + boot_smoke + qreg + host tests.

## Scholar
The table is now driven by the REAL syscall entry, not just unit calls — proving the wiring on the live path. Host test exercises dispatch(57/60/61); a gated lxproc cmd proves it in the booted kernel (fork→count1, exit→zombie, wait4→reap by ppid). This is the bookkeeping fork/wait4 maintain, now fed by actual syscalls — the spine the COW-fork hangs on next.

## Engineer
1. linuxabi.c: 3 case edits + 2 reset-site edits. 2. test_linuxabi.c: dispatch-driven lifecycle test. 3. efi_main.c gated lxproc cmd + qlxproc.ps1 + qreg. VERIFY host PASS + lxproc-ok-17 + forktest green + boot_smoke + qreg.

## Pathfinder
Table now lives on the syscall path. NEXT (node_plan): a GATED real-COW-fork (AMNI_COWFORK / forkcow.c flag) where fork dup_into-copies the caller image into a child CR3 + the cooperative scheduler runs the child under it to _exit + wait4 reaps via the table; DEFAULT stays vfork → forkcow.c (child writes a global+_exit, parent UNCHANGED) → forkexec.c. HONEST: table populated+reaped by the live path; address-space copy on fork is next.

## Verdict
MAJORITY: wire fork(57)/exit(60)/wait4(61) to populate+reap g_lx_proc observationally (Architect/Engineer), side-effects on the unchanged vfork flow with forktest green (Sentinel), proven on the live dispatch path host + QEMU (Scholar), gated real-COW-fork next (Pathfinder). HONEST: table now driven by the live syscall path; fork still returns vfork + does not yet copy the address space.
