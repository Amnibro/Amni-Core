# Guardian Council — v3.85.0: forkcow — integrate a REAL CR3 address-space copy with the live fork/exit/wait4 lifecycle (gated), parent UNCHANGED

v3.84 wired the g_lx_proc table to the live syscall path (observational). v3.82 ran a real program under forked CR3s (pgexec). Next: INTEGRATE them — a gated `forkcow` flow where the live linux fork(57)/exit(60)/wait4(61) lifecycle drives the process table AROUND a REAL dup_into address-space copy, the child runs on its own CR3 and diverges, and the PARENT's image is proven UNCHANGED. The full shape of a real COW fork, gated; default fork stays vfork.

## Architect
`amni_sub_forkcow_run(vaddr,pp,cp,seed,*child_out,*parent_out)` in ksubstrate.c: copy forkkid's .text to pp; direct-call validate (seed→seed+45); G=seed at pp+0x100000; build parent CR3 (g_win2); under firmware identity `dup_into` child CR3 (g_win3, snapshot seed); under the CHILD CR3 run forkkid once (child G→seed+45); read parent G under parent CR3 (==seed, UNCHANGED) + child G under child CR3 (==seed+45). Restore firmware CR3. Return parent==seed && child==seed+45. efi_main's gated `forkcow` cmd wraps it in the LIVE lifecycle: amni_linux_proc_reset → dispatch(57) fork (registers child in g_lx_proc, ret 0) → amni_sub_forkcow_run (the real address-space copy + divergence) → dispatch(60, child_out) child _exit (zombifies the entry, status=child_out) → dispatch(61,&st) parent wait4 (reaps, returns child pid+status) → verify parent UNCHANGED + child diverged + status round-trips + proc count 0.

## Sentinel
SAFEST: a gated `forkcow` shell cmd (like lxproc/pgexec), NOT in autorun/boot, NOT in the default fork path, does NOT change syscall-57's return (still vfork). cli around the CR3 work; firmware CR3 restored; caller+stack identity-mapped under both window CR3s (pgexec proves it); forkkid is a relocatable leaf. The dispatch(57/60/61) calls are exactly what lxproc already does safely (clean vfork state afterward + proc_reset). NO change to running binaries. Verify forktest green + boot_smoke + qreg.

## Scholar
This is the first time the REAL address-space copy and the REAL linux fork lifecycle run as ONE flow: a fork registers a child, the child gets its OWN copied memory (dup_into) and diverges on it, _exit zombifies it in the table, wait4 reaps it — and the parent's memory is untouched. That is precisely COW fork semantics. HONEST: still a gated probe with a stub child (not a real ET_EXEC calling fork()); the runtime syscall-57 swap is next.

## Engineer
1. ksubstrate.c: amni_sub_forkcow_run (reuse forkkid + dup_into + cow_build). 2. ksubstrate.h decl. 3. efi_main.c gated `forkcow` cmd (dispatch 57 + forkcow_run + dispatch 60/61 + checks + forkcow-ok-17). 4. qforkcow.ps1 + add to qreg. VERIFY forkcow-ok-17 + forktest green + boot_smoke + qreg.

## Pathfinder
forkcow integrates every piece (dup_into + g_lx_proc + the live lifecycle + parent-unchanged) — the blueprint for the runtime swap. NEXT (node_plan): replace vfork in syscall 57 with this COW-fork behind AMNI_COWFORK (child gets its own CR3, the cooperative scheduler swaps to g_lx_proc[].cr3, wait4 reaps via the table), default still vfork → forkcow.c as a real staged ET_EXEC that calls fork(). HONEST: integrated flow verified in a gated probe; runtime syscall-57 swap next.

## Verdict
MAJORITY: implement amni_sub_forkcow_run + a gated `forkcow` cmd that runs the live fork/exit/wait4 lifecycle around a real dup_into address-space copy with the parent proven unchanged (Architect/Engineer/Scholar), fully isolated from the default fork path + firmware-CR3-restored (Sentinel), runtime syscall-57 swap scoped next (Pathfinder). HONEST: integrated COW-fork flow in a gated probe; default fork still vfork; real-ET_EXEC-fork() next.
