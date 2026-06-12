# Design — the cowgate scheduled cow2 + #PF-COW (the last node-fork piece)

## Goal
Make a forked **cow2 child** copy-on-write lazily on ITS OWN pages during genuine time-sliced execution: the child faults on a read-only page in its own address space, the #PF handler copies it to a private frame, the child continues, and the parent's page is untouched — all while the child is a real scheduled process (sched_yield interleave), not a manually-switched test CR3.

## What the scheduler actually does (read-only analysis, linuxabi.c)
- **Fork (case 57/58):** `amni_sub_fork2_cr3n(cidx, win_vbase, win_phys, pcp, stack_vbase, stack_phys, scp)` builds the child CR3 `fk_cr3` and EAGERLY copies the child's 2MiB program window (`pcp`) + 2MiB stack window (`scp`). A `g_lx_pend[fi]` entry is registered with `forkstyle=1`, `fk_cr3`, `fk_progphys`, `fk_a0..a5`, `tid`. The child is NOT yet running.
- **Resume (lx_run_one, lines 230-237):** for a forkstyle task, the parent CR3 is saved to `g_lx_cow2_pcr3`; then either (parked) `amni_longjmp_cr3(&ctx, 1, fk_cr3)` — switch to fk_cr3 + longjmp into the parked frame — or (first start) an inline asm that loads `cr3=fk_cr3`, `rsp=child_stack`, restores flags (popfq → **interrupts ON**) + arg regs + callee-saved, and `jmp ret_rip`. The child then runs on fk_cr3.
- **Park (lx_park, line 264):** `amni_setjmp(&ctx)`; on the save path `amni_longjmp_cr3(g_lx_clone_cur, 2, g_lx_cow2_pcr3)` — switch back to the PARENT CR3 + longjmp to the parent's `myjmp` (back in lx_run_one at line 246). The parent resumes.
- **Child exit (case 60):** zombie-registers + `amni_longjmp_cr3(g_lx_clone_cur, 1, g_lx_cow2_pcr3)` back to the parent. **wait4 (case 61):** drains zombies, calling `lx_run_one()` to drive parked children to exit.

## What a cowgate needs (the requirements)
1. **A read-only target page in fk_cr3.** Today the child's pages are EAGERLY copied (already private), so there is nothing to COW. To demonstrate LAZY COW, one page must be mapped read-only in fk_cr3 — pointing at a SHARED physical frame (the parent's) — instead of eager-copied. That means either (a) a post-build walk of fk_cr3 to mark one page RO + repoint it at the shared frame, or (b) teaching `amni_sub_fork2_cr3n` to share-RO one page instead of copying it. Both touch crown-jewel code.
2. **The #PF handler + its working data mapped in fk_cr3.** When the child faults under fk_cr3, the CPU reads the IDT and runs `amni_sub_isr_pf` → `amni_sub_pf_dispatch`, which touches `g_split_pt`, `g_pf_pool`, `g_pf_live_pte`, `g_pf_live_copy`. ALL of these (code + data, kernel low phys) must be present in fk_cr3, or the #PF itself faults → double → triple fault. fk_cr3 already maps the kernel syscall path (the child does syscalls via LSTAR), so the kernel text is mapped; whether the COW BSS (`g_pf_pool`, `g_split_pt`) is mapped depends on `amni_sub_fork2_cr3n`'s identity coverage — **must be verified before any live run.**
3. **CR0.WP set while the child runs.** A supervisor write to a RO page only faults with CR0.WP=1. The child runs at CPL0 (the guest runs in the kernel's ring here), so WP must be set for its slice. node (the parent) runs RW pages only, so WP set is harmless for it — meaning **WP can be set once for the whole cowlazy run** and restored at the end, no per-slice toggle.
4. **vec14 installed in the live IDT for the run.** Since the ONLY RO page is the child's (the parent/node has none), vec14 can be installed ONCE at the cowlazy fork and restored at reap — **no per-slice IDT toggle needed** (the simplification). The parent never triggers vec14.

## The contained plan (when attempted)
A new gated `cowlazy:` prefix sets `g_lx_cowlazy=1` (default 0 → every existing path BYTE-identical). In case 57, AFTER `amni_sub_fork2_cr3n` builds fk_cr3 and ONLY if `g_lx_cowlazy`:
1. Walk fk_cr3 to a chosen target VA in the child's stack window; split its 2MiB to 4KiB (g_split_pt); mark the target 4KiB page RO pointing at a SHARED frame; set `g_pf_mode=2`, `g_pf_live_pte=&g_split_pt[idx]`, `g_pf_live_copy=<fresh frame>`.
2. Verify (assert) `g_pf_pool`/`g_split_pt`/the handler are reachable under fk_cr3 (identity coverage); if not, map them into fk_cr3.
3. Install vec14 in the live IDT (in-place, v3.164 style) + set CR0.WP — ONCE.
4. Let the scheduler run the child; the child writes the target VA → #PF (vec14, mode 2) → COW → fk_cr3 leaf repointed to the copy → child continues.
5. At reap (case 61) or child-exit (case 60), restore vec14 + CR0 + the firmware leaf.
6. Verify: the child saw its write (copy) + the shared frame (parent's view) is unchanged.

## Risk assessment (why it is deferred)
- Steps 1-2 require a **post-fork walk + modification of fk_cr3** (crown-jewel page tables) and a guarantee the COW BSS is mapped under fk_cr3 — unverified, and a wrong PTE under a live scheduled child triple-faults.
- The edit lives in case 57/60/61 (the cow2 fork path node's multiprocess future depends on). Even gated on `g_lx_cowlazy`, a mistake in the shared code risks `qforkcow*`/node.
- The proven primitives (v3.157-168) ALL run in a contained gated probe with full save/restore; the scheduled version runs inside the live scheduler where save/restore is far harder to guarantee.

**Conclusion:** the scheduled cowgate is a real, well-understood integration (this doc), but it is a crown-jewel edit that warrants a careful, dedicated, ideally human-overseen effort rather than an autonomous speculative one. The mechanism it would use is already fully host-verified in isolation (mode-2 live-CR3 COW v3.165; 2-CR3 isolation v3.166/167; over node's real regions v3.168). The remaining work is purely the safe insertion of that proven mechanism into the live scheduler with verified fk_cr3 coverage.

## Status
DESIGN COMPLETE (v3.169). **PREREQUISITE VERIFIED (v3.170, fkcov-17):** the cow2 child CR3 (built by `cow_build2`) IDENTITY-maps the first 16 GiB RW except the two COW windows, so the #PF handler (`amni_sub_isr_pf`) + the COW BSS (`g_pf_pool`, `g_split_pt`) are mapped PRESENT + RW under fk_cr3 — host-verified by a read-only page-table walk of a cow2-identical CR3 (`mapped=3 rw=3`). A scheduled cow2 child faulting under fk_cr3 therefore reaches the handler + its data with NO triple-fault from missing mappings. The requirement (2) above is RESOLVED.

Remaining for the insertion: requirement (1) — mark one page RO in fk_cr3 (a post-fork walk/repoint, or share-RO in `amni_sub_fork2_cr3n`) — and the gated case-57/60/61 edit (install vec14+CR0.WP once, restore at reap). That is a smaller, well-scoped crown-jewel change, deferred to a careful dedicated effort. All sub-mechanisms host-verified.
