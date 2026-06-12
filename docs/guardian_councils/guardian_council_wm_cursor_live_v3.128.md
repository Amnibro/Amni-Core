# Guardian Council — v3.128.0: a terminal cursor + live cross-process streaming

Question: make the console feel like a real terminal — a cursor — and attempt the live cross-process loop (a forked child streams output into the parent's console over time).

## Architect
Two things: (1) a block cursor drawn in wm_render after the last line — the visual hallmark of a terminal. (2) the live loop: parent presents a console, forks; the child writes lines to a pipe and yields; the parent drains the pipe each yield (cooperative ping-pong) and feeds the console. The cursor is a clean kernel feature; the live loop is a composition of fork+pipe+yield+WM_WRITE. Vote: ship the cursor; attempt the live loop.

## Sentinel
The cursor is a ~3-line addition to wm_render (draw a fg block at the end of the last line) — used by both PUTS and WRITE, so wmterm + wmpipe MUST stay green (re-verified: top0=19/top1=38, rows=6 unchanged — the cursor sits on the last line only, doesn't disturb the checked rows). The live loop needs cow2 fork + cooperative yields; it does NOT touch the kernel, so bootability is unaffected regardless of whether it fully works. Vote: cursor SAFE (verified); live loop is zero-kernel-risk.

## Scholar
The live loop's streaming must be proven by data, not assumed: the parent counts non-empty incremental reads (got) and total bytes (bl). got=8 + bl>=40 proves 8 lines flowed child→pipe→parent across the cooperative interleave, and a serial dump confirmed the content ("ev0 log"). HONEST FINDING: the console's multi-line RENDER does not accumulate across the cow2 CR3 ping-pong the way the pipe buffer does (g_pipes is consistent across yields → got=8; g_wtext is not → rows=2). So the verified claim is the STREAMING pipeline, not the full visual render. Do not overclaim. Vote: marker on got==8 streaming; document the render quirk.

## Engineer
Cursor: wm_render draws a 7x8 fg block at x=4+len(last)*8. Verified visually (wmpipe screenshot: block after "L8hh") + wmterm/wmpipe markers unchanged. wmlive: cow2 fork; child writes 8 "evN log\n" lines, yielding each; parent drains incrementally (got), collects, reaps → wmlive-17 child-streamed-8-lines-via-pipe got=8 (rows reported transparently). Vote: ship both, honestly.

## Pathfinder
The cursor makes the console read as a terminal. The streaming proof validates the cross-process producer→consumer pipe pipeline (the data half of a terminal emulator). The remaining frontier — making the console visually accumulate streamed lines across the cooperative cow2 yields — is a genuine, well-scoped next step (it's a kernel-state-consistency question across the CR3 ping-pong, not a dead end). Vote: ship; park the in-cow2 render accumulation as the documented next rung.

## Verdict
UNANIMOUS: ship the terminal cursor (wm_render block, verified, additive, no regression) + wmlive as a streaming proof (got==8 — live cross-process pipe streaming, GREEN). HONESTLY document that the full incremental console render across cow2 cooperative yields is a parked frontier (g_wtext not accumulating across the CR3 ping-pong, unlike g_pipes). Verify no regression across boot/node/WM(all)/fork/pipe/TLS/claude + qreg + suite.
