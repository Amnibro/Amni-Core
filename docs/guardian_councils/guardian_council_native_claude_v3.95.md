# Guardian Council — v3.95.0: serial fork+execve launcher (a real process launcher)

Question: how to ship a REAL fork()+execve() process launcher (the GUI-foundation primitive — a parent forks, the child replaces itself with a DIFFERENT program, the parent reaps its exit) without the concurrent-scheduler fragility that has been blocking forkcow3, and without corrupting the suspended parent's address space.

## Architect
The serial vfork-COW path (v3.87-91) is proven and reliable: parent suspended, child runs inline under its own COW CR3 to _exit, parent resumes via case 60. execve fits this exactly — the child REPLACES its image, so it never needs the parent's copied pages. The one hazard is the program window: `amni_sub_map_window` builds into `g_sub_*`, the SAME page tables the parent's window CR3 uses, so rebuilding a window for the new ELF would corrupt the suspended parent. VERDICT: load the new program INTO the child's existing COW window phys (`g_lx_cow_child_phys`, already mapped by g_win3 at 0x200000) and jump under the current child CR3 — true exec semantics, parent's g_sub untouched. No new page-table set needed.

## Sentinel
Bootability is sacred. The change must be gate-perfect: lx_execve_cb only takes the cow branch when `amni_linux_cow_active()` — for node/busybox/non-cow execve, `cowx=0` and the function is byte-identical (window_alloc never swapped, amni_linux_exec still called). The cow-exec jump must NOT reset the parent's vfork/proc lifecycle (a fresh amni_linux_exec resets it — that would orphan the parent). VERDICT: a dedicated `amni_linux_cow_exec_jump` that builds the new stack + jmps with NO state reset and NO CR3 switch (child already on g_win3). Verify boot_smoke + node + serial cow-fork after the build.

## Scholar
exec semantics: the child's image is wholly replaced; argv/envp/auxv rebuilt on a fresh stack; entry = the new ELF's linked entry. exectest is a static ET_EXEC at 0x200000 — minimal auxv suffices (no ld). The exec'd program's _exit IS the child's exit for vfork purposes → case 60 zombifies + resumes the parent with the exec'd program's status. Proof = BOTH the exec'd program's own marker (`exec-win-17`) AND the parent's post-reap marker (`forkexec-prog-17 launched`).

## Engineer
Minimal surface: (1) `amni_linux_cow_active()` + `amni_linux_cow_child_phys()` accessors; (2) `amni_linux_cow_exec_jump()` (build stack + jmp, no reset, no cr3 switch); (3) lx_execve_cb cow-aware — swap the registered window_alloc to a `cow_exec_alloc` that returns the child window phys (loader writes the new ELF into the already-mapped COW window), restore it, then cow_exec_jump; (4) programs/forkexec.c; (5) qforkexec.ps1 single-probe. Stack comes fresh from the loader's `alloc` (identity, mapped in g_win3). All gated on cow:.

## Pathfinder
This is the lower-risk fork of the road vs chasing the concurrent-scheduler #GP. It SHIPS a real capability TODAY: a process launcher = a shell forking+exec'ing a browser/Claude/Steam — exactly the GUI multiprocess foundation. The concurrent path (forkcow3) remains documented for a later dedicated attempt (move scheduler bookkeeping off the guest stack). VERDICT: ship serial fork+exec now; it advances the north star without risking boot.

## Decision
UNANIMOUS: load the new program into the child's existing COW window + a non-resetting, no-CR3-switch cow-exec jump, gated on cow:. Parent's window untouched, concurrent-scheduler fragility avoided. VERIFIED: `linux cow:/forkexec` → exec-win-17 + forkexec-prog-17 launched, exit 0, ENOSYS none; boot_smoke PASS, node + serial cow-fork green. Shipped v3.95.0.
