# Checklist — v3.178.0: concurrent multi-program tiled desktop

- [x] Scan: WM is a real desktop; demo the multi-process north star — 3 concurrent programs each streaming DISTINCT live output into its own tiled window (browser-beside-Claude-beside-Steam shape)
- [x] Guardian council (docs/guardian_councils/guardian_council_wmtiled_v3.178.md) — unanimous, ZERO kernel edit (pure cow2 + WM orchestration), grid-via-move keeps output visible
- [x] NO kernel file edited (pure-userspace new prog) -> boot/node/all probes byte-identical by construction; no backup needed (none touched)
- [x] wmtiled.c: present 3 windows, move to a row (60,80)/(300,80)/(540,80), title Browser/Claude/Steam; pipe2 x3; fork (57) x3 under cow2, each child kid(wfd,l0,l1,l2,code) writes 3 DISTINCT lines + sched_yield + exit; parent drains all 3 + wm-writes into the matching window; bandrows x3; wait4 x3; marker wmtiled-17 gABC + rABC; PARK for screenshot. Reuses wmcc render + bandrows
- [x] Tiled via efi_wm_move (NOT snap -- snap's solid fill would HIDE the streamed text); each window keeps its surface visible -> distinct output provable
- [x] programs/build.sh + scripts/build_all.sh staging + bash build_all + fetch_node (build_all wipes ESP)
- [x] VERIFIED `linux cow2:/wmtiled`: 3 children forked (separate cr3 pid 2/3/4) -> `wmtiled-17 three-concurrent-programs-tiled gABC=333 rABC=333` + RESULT True (each child's 3 lines arrived + each window rendered 3 distinct rows + all reaped)
- [x] SCREENSHOT delivered to the maintainer (build/wmtiled.png): Browser/Claude/Steam windows tiled in a row, each with DISTINCT live output, all 3 in the dock + tray clock
- [x] NO regression: qwmcc (cow2 concurrency) + qnode (node True/True) green; full qreg ALL-REG-PASS + every probe True (wrapper exit-1 = runner cleanup, content all green; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.177.0 -> 3.178.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = windows small due to WSURF_MAX surface cap; concurrency/isolation/rendering 100% real) + pushed origin/master
- [x] memory file updated
