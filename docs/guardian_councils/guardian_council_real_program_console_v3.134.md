# Guardian Council — v3.134.0: a real program's stdout in a console window

Question: render a REAL exec'd program's live output in a WM console window — the genuine terminal emulator.

## Architect
Compose the proven pieces: fork (cow2, v3.112) → child dup2(pipe_w, 1) (v3.119/120) → execve a real program (busybox, v3.114) → parent drains the pipe + AMNI_WM_WRITE (v3.127) into a console (v3.126), now reliable across the cooperative scheduler thanks to the v3.133 arg-register fix. The program's stdout becomes the console's content. NO new kernel code — this is an integration capability on existing primitives. Vote: ship it as a real program → window pipeline.

## Sentinel
NO kernel change this iteration (userspace test + build/staging only) → the kernel BOOTX64.EFI is byte-identical to v3.133 (git confirms no src/kernel diff), so boot/node/all probes are unaffected by construction. The one subtlety: the cow2 fd table is SHARED, so the child's dup2(pipe_w, 1) also redirects the parent's fd 1 → the parent prints its verification marker via fd 2 (stderr), which efi_sys_write routes to the console/serial (line 166: fd==1||fd==2). Vote: SAFE.

## Scholar
Verify it's a REAL program's output, not a fabricated string. busybox seq 1 6 emits "1\n2\n3\n4\n5\n6\n" (12 bytes). The parent reaps the child, reads the pipe (n bytes), AMNI_WM_WRITEs the raw chunk, and counts text rows: assert n>0 && rows>=3 (got n=12, rows=6 — all six lines). The screenshot shows 1..6 rendered by busybox, not by the test. Vote: byte-count + row-count + visual.

## Engineer
wmexec.c (cow2): present a console; pipe; fork; child dup2(pf[1],1) + execve("/bin/busybox", {busybox,seq,1,6}); parent wait4 + read(pf[0]) + AMNI_WM_WRITE + bandcount rows + marker via fd 2 → wmexec-17 real-program-output-in-console n=12 rows=6. Vote: ship.

## Pathfinder
This is THE terminal emulator: a window showing a real process's output, captured over a pipe. It is exactly the surface Claude Code's (or any program's) output lands on inside Amni-Core. The pieces — concurrent fork, dup2, exec, pipe, the multi-yield fix, the WM console — now compose end-to-end. Next: a live-incremental variant (a program that yields between lines), multiple program windows, or wiring node's output here. Vote: ship; this closes the terminal-emulator arc.

## Verdict
UNANIMOUS: ship wmexec-17 — a real fork+exec'd program (busybox seq 1 6) with stdout dup2'd to a pipe, drained by the parent and rendered into a WM console window. NO kernel change → zero regression risk; still run boot/qreg/suite + the busybox/fork/WM probes. The parent's marker goes via fd 2 because the cow2 fd table is shared.
