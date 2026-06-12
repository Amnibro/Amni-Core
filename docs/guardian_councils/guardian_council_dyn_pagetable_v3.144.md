# Guardian Council — v3.144.0: dynamic page-table pool + cow2 register-correct fork

**Question:** v3.143 scaled cow2 to 4 children via two hand-picked static window sets. Make the page-table sets allocator-driven (arbitrary-ish N, not a hand-coded ternary) and prove 5+ concurrent isolated children. (During the work a deeper bug surfaced: cow2 children's stack-local variables were corrupted for some children — root-caused to callee-saved registers not being restored on the cow2 child's first-start.)

## Architect
Two distinct things: (1) the page-table window sets, and (2) the fork's register fidelity. For (1) replace the static g_win3/g_win4/g_cow2x ternary with a bump allocator over a kernel pool (g_cow2pool), handing out a fresh set per child, reset on each cow2 arm. For (2) the cow2 forkstyle first-start must restore the parent's full callee-saved register state — fork semantics require the child to be a register-exact copy. **Vote: bump allocator + restore callee-saved regs on first-start.**

## Sentinel
The register-restore touches the hottest asm path — every cow2 child's first-start. Blast radius = every concurrent-fork probe. Mitigation: the saved regs are already on the parent's stack (LSTAR saves rbx/rbp/r12-r15 at [rsp-64..-24] on syscall entry), and the child's stack is a byte-copy at the same vaddr, so restoring from [fk_rsp-64..-24] is exactly the values the normal LSTAR exit would restore — no new state, just replicating the proven epilogue. Re-verify EVERY cow2 probe + node + boot; revert on any break. **Vote: yes, it mirrors the existing LSTAR exit restore.**

## Scholar
The bug was textbook: with -O2 the compiler kept some stack-local fd values in callee-saved registers across the fork() syscall; the cow2 first-start only set rdi-r9/rax and zeroed rbp, leaving rbx/r12-r15 as garbage — so children whose fds lived in those registers wrote to the wrong fd (verified via a per-child serial trace: children 1,2 wrote to fd ≡0 mod 10 and got write=0). Restoring all six callee-saved regs from the child's stack copy fixes it at the root. This is the same class as the v3.112 LSTAR callee-save and v3.133 arg-register fixes. **Vote: yes; it's the correct, root-cause fix.**

## Engineer
Diff: (1) ksubstrate.c — g_cow2pool[6] + g_cow2pool_n bump counter + amni_sub_cow2_pt_reset(); amni_sub_fork2_cr3n hands out g_win3 (idx0) / g_win4 (idx1) / next pool slot (idx>=2), returns 0 when exhausted. (2) linuxabi.c — case-57 bound <8; the forkstyle first-start asm restores rbx/rbp/r12-r15 from [rsp-64..-24] (replacing `xor rbp`); call amni_sub_cow2_pt_reset() on arm + both reset paths. (3) efi_main.c — pool 0x1200000 -> 0x2200000 + banner "up to 8". Prove with wmcc5: 5 children with STACK-LOCAL arrays (no BSS workaround) all stream + reap. **Vote: yes.**

## Pathfinder
Register-correct fork is a far bigger deal than the child count: real programs (node's libuv, a browser's helpers) keep state in registers across fork — without this they'd corrupt silently. Combined with the allocator, cow2 is now a substrate real multi-process programs can trust, not just hand-written BSS-only tests. **Vote: yes — this is the substrate maturing.**

## Verdict
**Unanimous (5/5):** ship the bump-allocated page-table pool (capacity 8) AND the callee-saved-register restore on the cow2 child first-start. Prove with wmcc5 (5 isolated children, stack-local arrays, all streaming + all reaped). Verify the full concurrent-fork probe set + node + claude + boot + qreg + suite. Honest note: the pool backing store is still a fixed BSS array (cap 8) — a true page-frame allocator for unbounded N is the next rung; but children are now register-correct, which is the deeper win.
