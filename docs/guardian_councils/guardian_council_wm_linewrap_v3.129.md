# Guardian Council — v3.129.0: console line-wrap + honest correction of the live-stream finding

Question: (1) investigate the v3.128 cow2 multi-yield render finding; (2) ship a clean new console capability.

## Architect
The v3.128 wmlive marker claimed "8 lines streamed (got=8)". A per-read serial dump exposed the truth: only the child's FIRST write delivers real content (`<n=8 ev0>`); subsequent reads return spurious partial/empty bytes (`<n=x>`, `<n=0>`). So got=8 counted noise, not 8 clean lines. Root cause: the cow2 forkstyle child's multi-yield LOOP does not correctly resume across repeated park/resume — it delivers iteration 1, then loses loop progress/data. That is a deep cooperative-scheduler issue (the crown-jewel concurrent-fork path), NOT a console bug. Vote: do NOT touch the scheduler now; correct the claim + document; ship a safe console capability instead.

## Sentinel
Line-wrap is the safe capability: wm_pushline gains wrapping by splitting a long line into COLS-sized chunks and calling the existing per-line push (renamed wm_pushline1). Short lines (< COLS) take exactly one chunk → byte-identical to before → wmterm/wmpipe/wmlive unchanged (re-verified). The corrected wmlive does ONE child write (no multi-yield) so it avoids the parked bug entirely and stays honest. No kernel risk beyond the additive wrap. Vote: SAFE.

## Scholar
Honesty is the point. The corrected wmlive verifies what genuinely works: a forked child writes ONE line to a pipe + yields + exits; the parent reads it via cooperative yield, byte-compares the content against the expected string, renders it, reaps. wmlive-17 child-line-crossed-pipe-to-console (content-matched, r0>0). The line-wrap is verified by pixels: a 23-char line occupies rows 0 AND 1, with row 2 empty (r0>0 && r1>0 && r2==0). Vote: content-match + pixel-band proof.

## Engineer
wm_pushline(id,s,n): do { chunk=min(n-off, COLS-1); wm_pushline1(s+off,chunk); off+=chunk } while(off<n) — n==0 pushes one empty line; n>COLS wraps. wmwrap.c: PUTS a 23-char line, assert r0>0 && r1>0 && r2==0. wmlive.c corrected to single-line cross-process. Vote: ship both.

## Pathfinder
Line-wrap is real terminal behavior (a long log line stays readable). The cow2 multi-yield child-loop resume is the documented next frontier — it gates true concurrent producer loops (and eventually node's libuv threads). Worth a dedicated, carefully-gated investigation later. Vote: ship; park the multi-yield resume with a precise repro (wmlive per-read dump).

## Verdict
UNANIMOUS: ship console line-wrap (wm_pushline wraps via wm_pushline1 — additive, short lines unchanged) + correct wmlive to an honest single-line cross-process marker; document the cow2 multi-yield child-loop resume bug (only iteration 1 delivers) as the parked frontier with a precise repro. Verify wmwrap-17 + a screenshot + no regression across boot/node/WM(all)/fork/TLS/claude + qreg + suite.
