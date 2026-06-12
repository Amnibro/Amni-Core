# Guardian Council — v3.142.0: cow2 multi-zombie reaper

**Question:** v3.141 proved two concurrent programs stream into two windows, but honestly flagged that cow2 `wait4` tracks a single zombie (`g_lx_zpid`) — so when both children exit during the parent's drain loop, the SECOND `wait4` returns -10. How do we let a parent reap BOTH (and eventually N) concurrent children cleanly, without disturbing the proven vfork/clone/cow: single-process reap?

## Architect
The single-slot model (`g_lx_zpid/g_lx_zstatus/g_lx_zreaped`) is exactly the bottleneck — the second exiting child overwrites the first's pid. The right shape is a small zombie TABLE keyed by pid that exit pushes onto and wait4 pops a matching entry from. Keep it cow2-scoped: the vfork path keeps its single slot byte-identical. **Vote: a per-cow2 zombie table, gated to `g_lx_cow2_live`.**

## Sentinel
A kernel edit to the exit/wait path is genuinely risky — it's the process-lifecycle core. The mitigation is tight gating: the table only ever runs when `g_lx_cow2_live` is set (the cow2 prefix), and the existing `if(g_lx_zpid&&!g_lx_zreaped)` branch stays exactly as-is for everything else. Re-verify EVERY concurrent-fork probe + node + boot after building. **Vote: yes, with the vfork branch untouched and full regression.**

## Scholar
wait4 semantics: `a0` is the requested pid (>0 = specific, <=0 = any). The table lets wait4 match the requested pid regardless of exit order — order-independence is the whole point. The exit status convention `(status&0xff)<<8` is preserved. waitid (247) keeps its `a1`-is-id / `a2`-is-infop parity. **Vote: yes; match by requested pid, preserve status encoding.**

## Engineer
Minimal diff: (1) `g_lx_zt[8]{pid,status}` + `g_lx_zt_n`; (2) case 60 cow2 branch pushes `{tid,a0}` instead of writing the single slot; (3) case 61 cow2 branch drives children via lx_run_one until a matching zombie appears, pops it, reaps, returns its pid — else -10; the non-cow2 path falls through to the unchanged single-zombie check; (4) reset `g_lx_zt_n=0` in both reset paths. Verify with wmcc2 asserting w1==pid1 AND w2==pid2 AND the recovered exit codes (5,6). **Vote: yes, exactly this.**

## Pathfinder
This is the real foundation rung: a shell/compositor that launches multiple windowed programs MUST be able to reap each one as it exits. Two clean reaps today generalizes to the N children a desktop session spawns (browser tabs, Electron helpers, Steam). Bound stays 2 (the spare page-table sets) but the reaper is now N-ready. **Vote: yes — it unblocks multi-child process management.**

## Verdict
**Unanimous (5/5):** ship the cow2 multi-zombie reaper. A `g_lx_zt[8]` table gated to `g_lx_cow2_live`; exit pushes, wait4 pops a pid-matched entry; the vfork/clone/cow: single-zombie path stays byte-identical. Verify wmcc2 (both reaps + exit codes 5/6) + the full concurrent-fork probe set + node + claude + boot + qreg + suite.
