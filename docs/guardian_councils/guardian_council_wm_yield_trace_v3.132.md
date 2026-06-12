# Guardian Council — v3.132.0: cow2 multi-yield interleave proof + a trace that narrowed the bug 3x

Question: trace the cow2 multi-yield bug to its real cause; ship what's actually verified.

## Architect
A controlled serial trace (wmyield, cow2 fork, writes to fd 1 — bypassing the pipe) settles two things v3.131 left open. (1) STRAIGHT-LINE multi-yield WORKS: parent and child ping-pong cleanly across 3 yields — serial shows P0,C0,P1,C1,P2,C2 and the child reaches exit(7) and is reaped. So the cow2 resume itself is sound for straight-line code; the v3.130 AND the "child resume is broken" theories are both wrong. (2) The failure splits into two narrower bugs. Vote: ship the straight-line interleave as a verified capability; document the two narrowed bugs precisely.

## Sentinel
This iteration changes NO kernel code — wmyield is a userspace test + a build/staging entry. So boot/node/all WM probes are byte-identical to v3.131 (the kernel BOOTX64.EFI was not rebuilt). Zero regression risk by construction. Vote: SAFE.

## Scholar
The narrowed findings, each with a repro: (a) cow2 multi-yield + a PIPE delivers ONLY the first read across yields — wmyield(unrolled, pipe, 3 exchanges) → g0=1, g1=0, g2=0; the child writes each line (proven by the serial variant) but the parent's 2nd+ pipe read returns nothing. (b) cow2 + LOOPS (backward branches) around yields produce CHAOTIC re-execution — wmyield(loop) → scrambled L0..L3 with duplicated parent tail markers. So the wmlive "only 1 line" symptom is NOT a console bug and NOT the scheduler resume — it is the pipe-across-cooperative-yields path and/or loop control. Both are below the WM layer and away from the first-start fork path. Vote: precise, honest, repro-backed.

## Engineer
wmyield.c (cow2, straight-line): child writes C0/C1/C2 to serial with a yield between each, exits 7; parent writes P0/P1/P2 with yields, reaps, asserts status==7 → wmyield-17 cow2-multiyield-interleave. status==7 proves the child completed all 3 yield cycles (every resume worked); the serial P/C interleave shows the ping-pong. Vote: ship.

## Pathfinder
This converts a vague "multi-yield is broken" into three sharp facts: straight-line multi-yield WORKS (now a green capability), PIPE-across-yields drops everything after the first exchange, and LOOPS-around-yields corrupt control flow. The true live console now has two concrete, smaller targets (the pipe read path, the loop/branch resume) instead of one fuzzy scheduler fear. Vote: ship the proof + the findings; pick one narrowed target next.

## Verdict
UNANIMOUS: ship wmyield-17 (cow2 cooperative MULTI-yield interleave, straight-line, status-7-verified) as a real capability; document the two narrowed bugs (PIPE-across-yields delivers only the first read; LOOPS-around-yields corrupt control flow) with repros. No kernel change → zero regression risk; still run qreg + suite. Next: target the pipe-across-yields read path or the loop/branch resume specifically.
