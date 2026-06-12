# Guardian Council — v3.158.0: a frame allocator + multi-page COW (the #PF handler copies any page)

**Question:** v3.157 proved a single #PF-driven COW page with one pre-reserved copy. Make it general: a frame allocator so the handler copies ARBITRARY faulting pages on demand — fault N distinct read-only pages, each gets its own private copy. The node-fork-grade COW.

## Architect
Extend the proven v3.157 handler with a frame pool + on-fault allocation: on each #PF, walk CR2 to the leaf PD entry, allocate the next 2MiB frame from a BSS pool, copy the faulting page into it, repoint the PTE. The handler gains a mode flag — mode 0 keeps v3.157's single-page path byte-identical; mode 1 does the walk + allocate + copy. **Vote: one shared handler, mode-gated; v3.157 untouched.**

## Sentinel
This is the same gated-probe discipline (install/restore IDT, CR3, CR0; runs only via the ioctl). v3.157's `amni_sub_cowfault_probe` now explicitly sets `g_pf_mode=0` so it's robust regardless of probe order, and qcowfault must stay green. A separate ioctl (0x41570012) + program (cowfaultn) keeps the new path isolated. Re-verify cowfault + node + cow2 + boot. **Vote: yes; mode-0 set in v3.157, separate ioctl, broad re-verify.**

## Scholar
The verification is strict and per-page: 3 distinct vaddrs (1/2/3 GiB) map to 3 distinct read-only originals with distinct data patterns; writing each faults; the marker passes only if trap_count==3, vec==14, handled==3, the allocator handed out exactly 3 frames (g_pf_next==3), each retry returned its own sentinel, AND for all three — the copy received the sentinel, the copy PRESERVED the original's data pattern, and the ORIGINAL page is unchanged (both word 0 and the pattern). That's three independent COW isolations from a live allocator. **Vote: yes; genuinely multi-page, allocator-backed COW.**

## Engineer
ksubstrate.c: `amni_sub_pf_dispatch` gains a mode-1 branch — `wi/wj` from CR2 → `&g_sub_pd[wi][wj]`, extract the original phys from the entry, `np = pool_base + (3+next)*2MiB`, copy orig→np, repoint RW, invlpg. `amni_sub_cowfaultn_probe` builds 3 RO windows over a 16MiB pool (originals at frames 0-2, copies bump-allocated from frame 3), installs the IDT, CR0.WP, CR3-switch, writes all three, restores, verifies. Exposed via ioctl 0x41570012; cowfaultn.c triggers it. **Vote: yes.**

## Pathfinder
A handler that COWs any faulting page from a real allocator is the working core of node-fork: on a node-context fork, every page the child writes gets a private copy on demand, the rest stay shared read-only. With the allocator proven, the last step is wiring node's regions through this handler on fork. The Electron unlock is two-thirds built and every piece is verified. **Vote: yes — the allocator-backed COW is the engine.**

## Verdict
**Unanimous (5/5):** ship the frame allocator + multi-page COW probe. The #PF handler now copies arbitrary faulting pages from a 2MiB-frame pool; verified by three distinct RO pages each getting a private copy (cowfaultn-17, n=3, vec=14, all per-page COW asserts). Gated behind ioctl 0x41570012; v3.157 cowfault made mode-explicit and re-verified; boot/node/cow2/all probes green. Honest note: this proves allocator-backed multi-page COW in a self-contained probe; the final step is integrating it into node's real fork (mark node's regions read-only per-region, run the child under this handler).
