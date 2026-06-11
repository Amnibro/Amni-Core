# Guardian Council — v3.94.0: solve live-fork blocker (A) — make the win_exec guest stack 2 MiB-aligned (one cow_build2 window the child CR3 can isolate)

The live concurrent fork is blocked because the win_exec guest stack is `alloc()`'d 4 KB-aligned/arbitrary so the 2 MB-page child CR3 can't cleanly remap it to a copy. DEFAULT_STACK_SIZE is only 64 KB — tiny. Fix: allocate the win_exec stack 2 MiB-ALIGNED (and ≤2 MiB) so it is exactly ONE cow_build2 window, then the child CR3 can copy+remap it like the program window. Contained to win_exec; verify all win_exec programs stay green.

## Architect
loader_elf.c stack alloc (line 347-351): for `out->win_exec`, cap stack_sz at 2 MiB (64 KB default fits) and allocate 2 MiB-aligned — over-alloc `stack_sz + 0x200000`, round the base up to 0x200000. `out->stack_base` = the aligned base, `out->stack_size` = stack_sz. Non-win_exec (node etc.) unchanged. Expose the aligned base via `amni_linux_set_stack_win(vbase, phys)` (efi_main calls it for win_exec from limg.stack_base, identity phys) + a getter, so the future fork(57) can map+copy it and so a gated `stackwin` cmd can verify the base is 2 MiB-aligned.

## Sentinel
win_exec programs (exectest, forktest, forkcow, forkcow2, coforked) ALL use this stack — the change MUST keep them green (their stack just moves to an aligned address; 64 KB << 2 MiB so it fits one window). Non-win_exec untouched. No CR3/scheduler/fork-path change yet. Verify exectest/forktest/forkcow/coforked + node + boot after the build (riskiest area is the loader stack alloc).

## Scholar
A concurrent COW child must run at the SAME stack vaddr as the parent but on a copied phys via its CR3. The window CR3 uses 2 MB pages, so the stack must live in one 2 MB-aligned window. 2 MiB-aligning the (tiny) win_exec stack makes it exactly that — the precise fix for blocker (A). The `stackwin` cmd verifies the alignment is actually applied to a real program's stack.

## Engineer
1. loader_elf.c: win_exec stack 2 MiB-aligned + ≤2 MiB. 2. linuxabi.c: g_lx_stack_vbase/phys + amni_linux_set_stack_win + amni_linux_stack_vbase getter (decls in .h). 3. efi_main.c: linux cmd calls set_stack_win(limg.stack_base) for win_exec; gated `stackwin` cmd reports the base + aligned? + stackwin-ok-17. 4. qstackwin.ps1 + add `linux /forkcow` then `stackwin` to qreg. VERIFY stackwin-ok-17 + ALL win_exec programs green + node + boot.

## Pathfinder
Blocker (A) solved: the win_exec stack is now one isolatable window. NEXT (blocker B, then the live fork): wire sched_yield(24) (cowfork mode) to drive lx_run_one (parent→child) / lx_park (child→parent) + add the optional CR3 to lx_run_one/lx_park (cr3==0 = clone path unchanged); fork(57) cowfork builds the child CR3 covering BOTH the program window AND the now-aligned stack window (cow_build2), copies both, registers the child as a g_lx_pend entry → forkcow3.c concurrent. HONEST: stack-mapping prerequisite done; the scheduler wiring + fork registration is the next focused step.

## Verdict
MAJORITY: 2 MiB-align the win_exec guest stack (≤2 MiB) so it is one isolatable window + a gated `stackwin` cmd verifying the alignment (Architect/Engineer/Scholar), contained to win_exec with all those programs verified green (Sentinel), with blocker B (sched_yield + g_lx_pend CR3) scoped next (Pathfinder). HONEST: blocker (A) stack-mapping solved; live scheduler wiring next.
