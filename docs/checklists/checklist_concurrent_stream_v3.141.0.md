# Checklist — v3.141.0: two concurrent programs streaming into two windows

- [x] Scan: WM toolkit complete (v3.140 taskbar click-restore); the missing proof is true multi-process concurrency; cow2 supports 2 forkstyle children + v3.133 multi-yield fix
- [x] Guardian council (docs/guardian_councils/guardian_council_concurrent_stream_v3.141.md) — unanimous, pure userspace, zero kernel change
- [x] No kernel edit this iteration -> no kernel backup needed; verified `git status src/kernel include` shows NO diff (kernel byte-identical to v3.140)
- [x] wmcc.c (present 2 consoles; MOVE B to (40,150); 2 pipes; fork TWO cow2 children, each writes 3 lines to its own pipe across yields; parent drains both pipes 12 iterations + AMNI_WM_WRITE into both windows; bandrows readback rA/rB; reap) + build.sh recipe + build_all.sh staging
- [x] qwmcc.ps1 (serial, port 55740) + qwmcc_shot.ps1 (screendump, ports 55742/55744)
- [x] Build clean (clang ET_EXEC, -O2)
- [x] VERIFIED `linux cow2:/wmcc`: `wmcc-17 two-concurrent-programs-streaming gA=3 gB=3 rA=3 rB=3` + exit 0 (both children forked with separate cr3: pid2=7dacb000, pid3=7dacc000; both delivered 3 lines; both windows rendered 3 rows)
- [x] SCREENSHOT delivered: two windows side-by-side, A top (A0/A1/A2) + B bottom (B0/B1/B2)
- [x] KNOWN LIMITATION documented honestly: cow2 wait4 tracks one zombie (g_lx_zpid); second wait4 returns -10 when both children exit during the drain loop. Marker hinges on the PROVEN concurrency (gA/gB/rA/rB), not the double-reap. Next rung = a multi-zombie reaper.
- [x] NO regression (single-probes): boot PASS; wmstream-17, wmtwo, wmclick-17, qreg sanity
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.140.0 -> 3.141.0
- [x] commit (NO coauthor trailer) + pushed origin/master
- [x] memory file updated (concurrent two-program streaming)
