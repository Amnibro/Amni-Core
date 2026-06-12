# Guardian Council — v3.141.0: two concurrent programs streaming into two windows

**Question:** How to demonstrate TRUE simultaneous multi-process concurrency on the WM — two cow2 children alive at once, each streaming its own live output into its own window — proving the v3.133 multi-yield arg-register fix powers real concurrency (the foundation for multi-process GUI: browser + Claude Desktop + Steam each in its own window)?

## Architect
The WM toolkit is complete (present/write/move/minimize/taskbar). The missing proof is *concurrency*, not a new widget. Build a pure-userspace program: present two consoles, fork TWO cow2 children, each writes 3 lines to its OWN pipe across yields, the parent drains both pipes interleaved and renders each into the matching window. No kernel change — the substrate already supports 2 forkstyle children (g_lx_cow2_n<2). **Vote: userspace concurrent-stream demo, zero kernel risk.**

## Sentinel
Bootability is sacred. A zero-kernel-change iteration is the safest possible — node/claude/boot cannot regress because nothing they touch moved. Verify by `git status src/kernel` showing no diff, then run the sanity probe set anyway. **Vote: yes, and assert kernel byte-identical before commit.**

## Scholar
The cow2 wait4 tracks a single zombie (g_lx_zpid). With two children both exiting during the parent's drain loop, the SECOND wait4 returns -10 (the first zombie was already reaped). This is a known, honest limitation of the current cow2 reaper — it does NOT undermine the concurrency claim, which is proven by gotA/gotB (lines delivered) and rA/rB (rows rendered). Document it plainly; do not hide it behind a passing marker. **Vote: yes; marker hinges on the proven streaming, limitation noted.**

## Engineer
Reuse the proven wmstream scaffold: present + AMNI_WM_WRITE + bandrows readback. Two pipes, two children, parent loop 12 iterations draining both. Move window B to (40,150) so both are visible for the screenshot. Marker `wmcc-17 ... gA=3 gB=3 rA=3 rB=3` + a screenshot of both windows. **Vote: yes, clone the verified streaming harness.**

## Pathfinder
This is the keystone demo on the road to the GUI: if two arbitrary programs can stream concurrently into two windows TODAY, then a browser process and a Claude Desktop process can tomorrow — same primitive, bigger programs. The double-reap is the next rung (a multi-zombie reaper), parked honestly. **Vote: yes — ship the concurrency proof, log the reaper as the next frontier.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace two-concurrent-programs streaming demo. No kernel change. Marker hinges on the verified concurrency (gA=3 gB=3 rA=3 rB=3 + both windows rendered + screenshot). The cow2 single-zombie wait4 (second reap returns -10) is documented as a known limitation and the next rung — the concurrency itself is fully proven.
