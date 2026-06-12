# Checklist — v3.132.0: cow2 multi-yield interleave proof + bug narrowed 3x

- [x] Trace plan: cow2 child writes to SERIAL (fd 1) across yields, bypassing the pipe, to isolate the resume from the pipe
- [x] FINDING 1: straight-line multi-yield WORKS — wmyield (cow2, unrolled): serial P0,C0,P1,C1,P2,C2 clean ping-pong; child reaches exit(7), reaped. cow2 resume is sound for straight-line code (v3.130 + "resume broken" theories both wrong)
- [x] FINDING 2: cow2 multi-yield + PIPE delivers ONLY the first read across yields — wmyield(unrolled,pipe,3 exchanges) -> g0=1, g1=0, g2=0 (child writes each line, but parent's 2nd+ pipe read returns nothing)
- [x] FINDING 3: cow2 + LOOPS (backward branches) around yields -> chaotic re-execution (scrambled L0..L3, duplicated parent tail markers)
- [x] Conclusion: the wmlive "only 1 line" symptom is the PIPE-across-cooperative-yields path and/or LOOP control, NOT a console bug and NOT the scheduler first-start/resume
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_yield_trace_v3.132.md)
- [x] wmyield.c (cow2 straight-line: child C0/C1/C2 + yields + exit 7; parent P0/P1/P2 + yields + reap; assert status==7) + build.sh recipe + build_all.sh staging
- [x] qwmyield.ps1 (serial cow2:/wmyield, port 55704)
- [x] VERIFIED `linux cow2:/wmyield`: serial P0,C0,P1,C1,P2,C2 + wmyield-17 cow2-multiyield-interleave + exit 0 (status 7 = child completed all 3 yield cycles -> every resume worked)
- [x] NO kernel change this iteration (userspace test + build/staging only) -> boot/node/all WM probes byte-identical to v3.131
- [x] full qreg ALL-REG-PASS (True, on a clean re-run; first run wedged when QEMU died mid-run -> harness flake, not a regression) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.131.0 -> 3.132.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (multi-yield interleave proof + 3 narrowed findings)
