# Guardian Council — v3.143.0: scale cow2 past 2 concurrent children

**Question:** v3.142's multi-zombie reaper is N-ready, but the page-table pool is bound to 2 (g_win3/g_win4 are the only spare window sets, and the cow2 memory pool is 0xA00000 = enough for exactly 2 children). How do we let 3+ concurrent children fork — each its own isolated address space — without disturbing the proven 2-child path or the level-1 cow/coro paths that also use g_win3/g_win4?

## Architect
The bound is two physical things: (1) the page-table window sets, (2) the 2MiB-window memory pool. g_win3/g_win4 are SHARED with level-1 cow, coro, and the diagnostic forks — touching their selection risks those paths. The clean move is a NEW dedicated array used ONLY by cow2's `amni_sub_fork2_cr3n` for children beyond the first two; children 0/1 keep using g_win3/g_win4 exactly as before. **Vote: a dedicated cow2 page-table array for idx>=2, g_win3/g_win4 untouched.**

## Sentinel
This is the riskiest kind of change — page tables and a bigger boot-time allocation. Mitigations: (1) idx 0/1 take the IDENTICAL code path (same g_win3/g_win4, same cow_build2) so the 2-child probes (wmcc, wmcc2, forkcow3b) are byte-identical; (2) the new array is plain BSS (zero-init, no file-size change); (3) the pool grows only on the `cow2:` prefix, never on normal boot. Bound the idx (`idx<0||idx>=4 -> return 0`). Re-verify EVERY concurrent-fork probe + node + boot. **Vote: yes, with idx 0/1 byte-identical and the idx guard.**

## Scholar
Memory math for 4 children: child cidx uses prog@base+cidx*0x400000, stack@base+0x200000+cidx*0x400000. Child 3's stack ends at base+0x1000000 (16MiB). With up-to-0x200000 alignment slack, the pool must be >= 0x1200000 (18MiB). Each page-table set is pml4(4KiB)+pdpt(4KiB)+pd[16][512](64KiB) = 72KiB; two extra sets = 144KiB BSS. All within budget. **Vote: yes; alloc 0x1200000, two extra window sets.**

## Engineer
Minimal diff across 3 files: (1) ksubstrate.c — add `cow2pt_t g_cow2x[2]` (struct of pml4/pdpt/pd, aligned 4096, each member auto-aligned since sizes are 4KiB-multiples); `amni_sub_fork2_cr3n` selects g_win3 (idx0) / g_win4 (idx1) / g_cow2x[idx-2] (idx2,3) with an idx bound. (2) linuxabi.c — case 57 bound `g_lx_cow2_n<2 -> <4`. (3) efi_main.c — cow2 pool `0xA00000 -> 0x1200000` + banner "up to 4 children". Verify wmcc3: 3 children, 3 isolated cr3, 3 windows streaming, all 3 reaped with exit codes 3/4/5. **Vote: yes, exactly this.**

## Pathfinder
Three (and up to four) concurrent windowed programs is the visible shape of the GUI goal: a browser, Claude Desktop, and Steam are at minimum three top-level processes. Proving 3 isolated address spaces stream into 3 windows simultaneously — and the parent reaps each — is the concurrency story scaling beyond a toy pair. The next ceiling (truly dynamic page-table allocation for arbitrary N) is a known follow-on; 4 is a real, honest step up from 2. **Vote: yes — ship the scale to 4, log dynamic-N as the next rung.**

## Verdict
**Unanimous (5/5):** ship cow2 scaling to 4 concurrent children. A dedicated `g_cow2x[2]` page-table array for children 2/3 (children 0/1 stay byte-identical on g_win3/g_win4), the case-57 bound to 4, and the pool grown to 0x1200000. Verify wmcc3 (3 isolated children, 3 windows, all reaped) + the full concurrent-fork probe set + node + claude + boot + qreg + suite. Honest limitation to log: the bound is now 4 (static extra sets), not truly dynamic-N — dynamic page-table allocation is the next rung.
