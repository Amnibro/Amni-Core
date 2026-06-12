# Guardian Council — v3.178.0: concurrent multi-program tiled desktop

Question: the WM is a real tiling/floating desktop. Show the multi-process north star directly: N real programs running CONCURRENTLY, each streaming DISTINCT live output into its own window, tiled side-by-side + visible in the dock. The literal "browser beside Claude Desktop beside Steam" shape.

## Architect
This is pure orchestration of proven primitives — no new kernel capability needed. The cow2 concurrent-fork path (wmcc/wmcc3/wmcc5) already forks N isolated children (separate CR3) that stream distinct lines through pipes while the parent drains + renders each into its own window via the WM write verb. Scale it to 3, give each child distinct content, tile the three windows in a row, title them Browser/Claude/Steam. Vote: a new userspace prog, zero kernel edit.

## Sentinel
NO kernel file is touched → boot, node, every WM/COW probe is byte-identical by construction; the only new artifact is the prog + its runners. The prog runs via the cow2: prefix (the proven concurrent path) — it does NOT add a scheduler edit or a crown-jewel change. The one design call: snap would HIDE the streamed text (a snapped client is a solid fill), so tile via move (a grid), keeping each window's surface visible — that's what makes the DISTINCT output provable. Vote: YES, zero-kernel-risk, grid-via-move so the output stays visible.

## Scholar
Verify host-side: fork 3 cow2 children, each writes 3 DISTINCT lines (Browser: GET amni/200 OK/render; Claude: prompt/tool run/reply; Steam: library/launch/playing) to its own pipe across yields; the parent drains all 3 + renders each into its window; assert gA,gB,gC ≥ 3 (each child's lines all arrived) AND rA,rB,rC ≥ 3 (each window rendered 3 distinct text rows, sampled via the proven bandrows white-pixel scan) AND all 3 reaped (wait4). Distinct content per window is what makes it REAL (not the same text in N windows). Then PARK for a screenshot of the three tiled windows + the dock. Vote: gABC + rABC readback + reap + screenshot.

## Engineer
wmtiled.c: present 3 windows, move them to a row (60,80)/(300,80)/(540,80), title Browser/Claude/Steam; pipe2 ×3; fork (57) ×3 under cow2, each child = kid(wfd, l0,l1,l2, code) writing 3 distinct lines + sched_yield between + exit; parent loop: yield + read each pipe + wm-write into the matching window; bandrows ×3; wait4 ×3; marker `wmtiled-17 ... gABC=333 rABC=333`; PARK (while(1) nanosleep) so the windows survive for the screenshot. Reuses wmcc's render + bandrows verbatim. Vote: one prog, no kernel edit.

## Pathfinder
This is the most direct demonstration of the whole point — three independent processes, each isolated in its own address space, each painting its own live window, tiled like a real desktop, listed in the dock. It's the browser+Claude+Steam shape in miniature. Honest limit: the windows are small (the client surface is capped), but the concurrency + isolation + distinct rendering are 100% real. Vote: ship it, marker wmtiled-17, screenshot.

## Verdict — UNANIMOUS
Ship the concurrent multi-program tiled desktop (marker `wmtiled-17`): a pure-userspace prog that forks 3 isolated cow2 children (separate CR3), each streaming DISTINCT live output into its own tiled window (Browser/Claude/Steam), all visible in the dock + tray clock. Zero kernel edit → every existing probe byte-identical by construction. Tiled via move (not snap) so the distinct per-window output stays visible. wmtiled.c verifies gABC≥333 + rABC≥333 + all reaped + a screenshot. Honest limit: small windows (surface cap); the multi-process concurrency/isolation/rendering is real. Re-verify qwmcc (cow2) + qnode + qreg. Revert the prog on any break.
