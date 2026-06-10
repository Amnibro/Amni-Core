# Guardian Council — v3.70.0: multiprocess RUNG 1 — fork (vfork-class) + wait4

GUI foundation rung 1. Today linuxabi runs ONE process inline (syscall entry saves guest rsp/rip/flags; exit longjmps to g_lx_jmp). The cooperative clone scheduler (g_lx_pend + lx_run_one) context-switches THREADS within one address space (CLONE_VM). fork needs a child process. Full fork = separate address space (own CR3, same vaddrs, COW) — big + risky (CR3 switch mid-syscall could break boot/qreg). Rung 1 = the SAFE, real, verifiable subset.

## Architect
TRUE fork needs per-process CR3 (same vaddr → different phys) because a copied stack at a DIFFERENT vaddr breaks saved RBP/pointer chains. That's the big build (scope it). The SAFE rung-1 subset is **vfork semantics**: parent SUSPENDED; child resumes at the fork-return rip on the PARENT's real stack (same vaddr → no copy → no pointer breakage) with rax=0; child must `_exit`/`exec` (vfork contract → only pushes frames BELOW the parent's, never corrupts it); on child exit, parent resumes at the same rip with rax=child_pid. This is exactly the lx_run_one jump (jmp to ret_rip on a stack, rax=0) but on the parent's own rsp with the parent suspended. Reuses the existing setjmp/longjmp; NO CR3, NO copy.

## Sentinel
SAFETY IS EVERYTHING — don't break the working single-process path or boot. fork/vfork/wait4 are ADDITIVE new cases. The ONLY shared-path touch = capturing the vfork-child exit status: gate it behind a new "vfork child active" flag so non-forking binaries (node/rg/busybox) hit the EXACT existing exit longjmp → zero behavior change → qreg unaffected. Verify: full qreg ALL-REG-PASS + boot_smoke + suite, plus forktest.

## Scholar
fork-then-exec/_exit is the DOMINANT multiprocess pattern (shells, launchers, Chromium zygote, Steam) — all vfork-compatible. True fork-and-both-diverge (no exec) is rarer. So vfork-class fork covers most real spawning. wait4(61): child already ran+exited synchronously during vfork, so wait4 returns the recorded zombie status immediately. status = code<<8 (WEXITSTATUS).

## Engineer
1. Process/zombie table: pid counter + last-child {pid,status,reaped}. 2. fork(57)+vfork(58): alloc child pid; setjmp fork_resume; set g_lx_clone_cur=&fork_resume + vfork-active flag; jmp to g_lx_ret_rip on g_lx_guest_rsp with rax=0 (child); child _exit → capture g_lx_code as zombie status + longjmp back (jv=1); clear flag; return child_pid. 3. wait4(61): return zombie pid + write status<<8. 4. getpid/getppid basic. 5. forktest.c (vfork contract: child writes "forktest-child-17" + _exit(17); parent wait4 → writes "forktest-parent-17" + checks WEXITSTATUS==17). Add to qreg.

## Pathfinder
Ship vfork-class fork + wait4 verified by forktest = real multiprocess rung 1 (enables fork+exec, the spawning primitive every GUI app uses). Honestly scope full address-space-isolated COW fork (separate CR3) as rung 1.5. If the twice-return mechanism won't land safely this iter, ship the process-table + wait4 scaffolding + scope, never fake.

## Verdict
MAJORITY: implement vfork-semantics fork(57)+vfork(58) + wait4(61) reusing the cooperative jump (Architect/Engineer), gated so the existing exit path is untouched for non-forkers (Sentinel), verified by forktest + full regression (Pathfinder/Scholar). Scope full COW/separate-CR3 fork next.
