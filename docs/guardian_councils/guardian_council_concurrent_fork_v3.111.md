# Guardian Council — v3.111.0: concurrent-fork dump diagnostic (cow2:) — dual-window child CR3 + every start-input VERIFIED valid; the bad-ret_rip #GP hypothesis REFUTED

Question (the maintainer's GUI gate): the parked forkcow3 concurrent fork #GP'd — the child faulted at its first instruction under the child CR3 (CR2=0). Before rewriting the start asm, confirm WHAT is actually wrong: a bad ret_rip, a bad child stack, or a bad address-space copy?

## Architect
Build the diagnostic that the v3.95 localization asked for, with ZERO execution risk. A new gated `cow2:` prefix arms a level-2 cowfork; on `fork(57)` it builds the *dual-window* child CR3 (program window + the 2MiB-aligned stack window, both copied parent→child) via a new `amni_sub_fork2_cr3` (cow_build2 of g_win3 + a copy of both 2MiB windows), DUMPS the exact start-state (ret_rip, child rsp, stack vbase, program vbase/phys, child CR3, the copied program's first 8 bytes, stack-in-window), then FALLS THROUGH to the proven plain-vfork path so the program completes with no crash. No CR3 switch, no jump into the child — so it cannot triple-fault.

## Sentinel
Everything is gated on `g_lx_cowfork==2`, which ONLY the `cow2:` prefix sets. Normal `fork`/`vfork`/`cow:`/clone(cr3==0) evaluate the new ternary's `g_lx_cowfork==2&&...` to false → no-op → byte-identical behavior. The `cow:` parse prepends `!lcow2pref&&` (unchanged for a real `cow:` command) and the `forkcow` substring auto-arm is wrapped `lcow2pref?0:(...)` (unchanged for non-cow2). VERIFY boot + node + level-1 `cow:` forkcow + forkexec + the full qreg stay green.

## Scholar (the finding)
The dump (`linux cow2:/forkcow3`) reads: `rip=0x200007` (child resume = 7 bytes into _start, right after the fork `syscall` — **valid, nonzero**); `rsp=0x7c20ff20` with `sin=1` (child stack pointer is correctly **inside** the 2MiB stack window `[0x7c200000,+2MiB)`); `wvb=0x200000 wph=0x7bc00000` (program window maps vaddr 0x200000 → phys 0x7bc00000); `ccr3=0x7dacf000` (the dual-window child CR3 **built**); `pcpy=0x48050f00000039b8` → little-endian `b8 39 00 00 00 0f 05 48` = `mov eax,57; syscall; <REX>` — the program copy at child phys is **bit-exact** (forkcow3's `_start` IS `lsys0(57)`). CONCLUSION: **every input to the fork-style start is valid.** The CR2=0 #GP was NOT a bad ret_rip, a bad child rsp, or a bad copy — it was the START MECHANISM: the old path used single-window `amni_sub_dup_window` (program only, **stack unmapped**) + the clone pend-start (rbp=0/r9=fn, no fork-return register restore). The bad-ret_rip hypothesis is **refuted**.

## Engineer
ksubstrate.c: `amni_sub_fork2_cr3(vb1,pp1,cp1,vb2,pp2,cp2)` (copy both windows + cow_build2 g_win3, return child CR3). linuxabi.c: `g_lx_cow_stack_cp` + `amni_linux_set_cowfork2` + the case-57 cow2 diagnostic branch (build dual CR3 + dump + one-shot fall-through to vfork). efi_main.c: `cow2:` prefix parse + dual-window arm (efi_alloc 0x600000 → prog_cp + stack_cp) + skip the forkcow substring auto-arm under cow2. forkcow3.c + qforkcow3.ps1 promoted to real artifacts (build.sh recipe + build_all.sh staging list).

## Pathfinder
This is the de-risking rung the maintainer's concurrent-fork gate needed: the dual-window child address space is now BUILT and every start-input is PROVEN valid on-target. The next iteration is now unambiguous + low-uncertainty: in `lx_run_one`, give a cowfork pend entry a fork-style start (switch to `ccr3`; restore g_lx_a0..a5 → rdi/rsi/rdx/r10/r8/r9; popfq; rax=0; rsp=child_stack; jmpq ret_rip) and drive the interleave via `sched_yield(24)` (parent→lx_run_one, child→lx_park) + wait4 reap. With the stack now mapped (the v3.95 gap) and all inputs verified, the child should reach its first syscall (the `Y` marker).

## Decision
UNANIMOUS: ship the cow2 dump diagnostic. VERIFIED on-target: all start-inputs valid (ret_rip 0x200007, stack-in-window, bit-exact program copy, dual CR3 built); bad-ret_rip hypothesis refuted; root cause pinned to the start mechanism. NO regression: boot_smoke PASS, level-1 cow: forkcow True, node green, qreg ALL-REG-PASS. Shipped v3.111.0. NEXT: the fork-style start + sched_yield interleave (all inputs now confirmed).
