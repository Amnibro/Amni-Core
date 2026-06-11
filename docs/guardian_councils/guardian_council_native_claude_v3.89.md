# Guardian Council — v3.89.0: the full-context coroutine switch primitive (CR3 + register save/restore) — the basis for CONCURRENT fork

COW fork is vfork-serial (child runs to _exit before the parent resumes). Concurrency (compositor + client alive together) needs a cooperative context switch that saves/restores FULL register context AND swaps CR3 at a yield point. This iteration proves that primitive in isolation: two coroutines, each with its OWN CR3, interleave via real yields while staying memory-isolated → coro-ok-17. Gated probe; no live syscall change.

## Architect
`amni_sub_coro_switch(uint64_t* save_rsp, uint64_t load_rsp, uint64_t load_cr3)` (asm, mirrors amni_sub_switch's callee-saved push/pop + adds `mov load_cr3,%cr3`). `amni_sub_coro_probe(vaddr, ppA, ppB, *gA, *gB, *order_out, *order_len)`: build coro-A CR3 (g_win2: vaddr→ppA) + coro-B CR3 (g_win3: vaddr→ppB); zero the windowed global at each; seed two coroutine stacks (kernel BSS, identity) via amni_sub_seed_stack; cli; switch into coro_a. coro_a/coro_b each loop N times: increment `*(int*)(vaddr+0x100000)` (hits ITS phys via ITS CR3) + append to an order log + yield to the other (coro_a→B always; coro_b→A except its last → main). After 2N interleaved steps control returns to main (firmware CR3 restored); sti. Verify gA==N, gB==N (each only touched its own window), and the order log == "ABAB…" (proves they actually alternated). The coroutine's local loop counter survives yields because the switch preserves callee-saved regs + stack (exactly as amni_sub_sched_demo's threads already do).

## Sentinel
SAFEST: a gated `coro` shell cmd (like pgsched), NOT in autorun/boot, NOT in any program/fork path, NOT touching syscall 57 or the live scheduler. cli around the whole interleave; firmware CR3 restored at the end. Coroutine code + stacks + order log are identity-mapped under both window CR3s (only the windowed global differs), so the switch's CR3 swap is safe (every pg-probe proves running kernel code under these CR3s). Reuses the proven amni_sub_seed_stack/amni_sub_switch pattern. Verify boot_smoke + qreg.

## Scholar
amni_sub_sched_demo already interleaves two kthreads via cooperative yields within ONE address space; this adds the missing piece for processes — a CR3 swap inside the switch, so each coroutine resumes in its OWN address space. Per-coroutine memory isolation (same vaddr → different phys) + verified alternation = the green-thread-with-its-own-address-space primitive concurrent COW fork needs at sched_yield.

## Engineer
1. ksubstrate.c: amni_sub_coro_switch asm + amni_sub_coro_probe (reuse g_win2/g_win3 + cow_build + seed_stack). 2. ksubstrate.h decl. 3. efi_main.c gated `coro` cmd (efi_alloc 2×2MiB, call probe, print gA/gB + order + coro-ok-17). 4. qcoro.ps1 + add coro to qreg. VERIFY coro-ok-17 + boot_smoke + qreg.

## Pathfinder
The full-context coroutine switch is the missing piece for concurrency. NEXT (node_plan): wire it into the live path — at sched_yield(24) from a COW child, save its full guest context + switch CR3 to the parent (and back), so a forkcow3.c parent+child INTERLEAVE while memory-isolated; then generalize + demand-paged COW → a real compositor + client. HONEST: the switch primitive is verified in isolation this iteration; the live sched_yield integration is next.

## Verdict
MAJORITY: implement amni_sub_coro_switch + amni_sub_coro_probe (two coroutines, own CR3 each, interleave + memory-isolated) and a gated `coro` cmd (Architect/Engineer/Scholar), fully isolated from the live paths + firmware-CR3-restored (Sentinel), live sched_yield integration scoped next (Pathfinder). HONEST: full-context CR3 coroutine switch verified in isolation; not yet wired into live fork.
