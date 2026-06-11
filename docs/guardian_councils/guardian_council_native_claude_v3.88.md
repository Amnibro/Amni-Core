# Guardian Council — v3.88.0: multi-fork — a real program forks TWO sequential isolated COW children (each reaped, parent memory UNCHANGED)

v3.87 proved a real fork()→one isolated COW child. Next: prove it scales — a real program forks MULTIPLE children in sequence, each gets its own isolated COW address space, each is reaped by ppid, and the parent's memory survives BOTH. Real programs fork many children; this hardens the runtime COW fork for that. (True CONCURRENT parent+child scheduling — yield/resume — needs full register-context save/restore the current flat syscall path lacks; that bigger scheduler change is scoped next.)

## Architect
`programs/forkcow2.c` (ET_EXEC like forkcow): global `g=11`. fork → child1 sets `g=101` + `_exit(3)`; parent `wait4`(child1); fork → child2 sets `g=102` + `_exit(5)`; parent `wait4`(child2). Parent then checks its OWN `g` is still `11` (isolated from BOTH children), statuses 3 & 5, and distinct pids → prints `forkcow2-prog-17 isolated|shared`. The existing name-substring gate ("forkcow" ⊂ "forkcow2") auto-arms COW. Each fork dup_intos a fresh child CR3 (g_win3) from the parent's current window; child1 is reaped + cow_active cleared before child2's fork re-arms — so the single child_phys buffer is reused safely in sequence.

## Sentinel
SAFE: reuses the v3.87 gated machinery verbatim — no new kernel CR3 code, just a second program exercising it twice. Gated to the forkcow-name programs → forktest/node/busybox keep vfork. The only new runtime stress is two sequential dup_into/switch/switch-back cycles in one run; each completes (child _exit → parent CR3 restored) before the next. Verify forktest green + boot_smoke + qreg.

## Scholar
This proves the COW fork is reentrant: a parent can spawn child after child, each isolated, each reaped — the bookkeeping (g_lx_proc pid/ppid/zombie/reaped) and the CR3 dup/switch hold across multiple forks in one process. A compositor forks many clients; a shell forks many commands. Distinct child pids (2,3) + distinct statuses (3,5) + parent g unchanged = multi-child isolation proven.

## Engineer
1. programs/forkcow2.c. 2. programs/build.sh + build_all staging. 3. qforkcow2.ps1 + add `linux /forkcow2` to qreg. 4. tests/test_linuxabi.c: a fork→reap→fork→reap dispatch sequence (two children reaped by ppid in order). VERIFY forkcow2-prog-17 isolated + forktest green + boot_smoke + qreg + host suite.

## Pathfinder
Multi-child COW fork works. NEXT (node_plan, the big one): CONCURRENT parent+child — a CR3-switching cooperative scheduler with FULL register-context save/restore at a yield point (sched_yield) so parent and child interleave without the child having to _exit first; then a generalized AMNI_COWFORK opt-in for arbitrary programs; then demand-paged COW-on-write → a real compositor + client alive together. HONEST: sequential multi-fork verified; concurrent scheduling next.

## Verdict
MAJORITY: ship forkcow2.c proving multi-child sequential COW fork (each isolated + reaped, parent unchanged) + a host multi-child reap test (Architect/Engineer/Scholar), reusing the v3.87 gated machinery so default vfork is untouched (Sentinel), concurrent scheduling scoped next (Pathfinder). HONEST: sequential multi-fork; not yet concurrent.
