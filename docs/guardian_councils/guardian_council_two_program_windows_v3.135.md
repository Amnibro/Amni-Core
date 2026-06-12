# Guardian Council — v3.135.0: a multi-process desktop (two program windows)

Question: show TWO program windows at once — each a separate fork+exec'd program rendering into its own console — the multi-process desktop.

## Architect
Compose v3.134 twice: present two console windows; for each, pipe + fork + child dup2(pipe_w,1) + execve a busybox program + parent drains the pipe + AMNI_WM_WRITE into that window. Sequence the two (fork-reap-fork-reap) so the SHARED cow2 fd table's fd 1 points at the right pipe at the right time. Move the second window so both are visible (AMNI_WM_MOVE). NO new kernel code. Vote: ship as a composition.

## Sentinel
NO kernel change (userspace test + build/staging only) -> kernel byte-identical to v3.134 (git confirms), so boot/node/all probes are unaffected by construction. The two sequential cow2 forkstyle forks in one parent run are the only new stress -- verified to work (fork-reap-fork-reap, g_lx_cow2_n bound 2 covers it). The parent's marker goes via fd 2 (the last child's dup2 left fd 1 -> pipe). Vote: SAFE.

## Scholar
Verify BOTH windows show a real program's output, by pixels per window. Window A runs busybox seq 1 3 (-> 1,2,3); window B (moved to 40,150) runs busybox seq 4 6 (-> 4,5,6). Count text rows in each window's band: assert rA>=3 && rB>=3 (got rA=3, rB=3). The screenshot shows two distinct windows with 1/2/3 and 4/5/6. Vote: per-window row counts + visual.

## Engineer
wmtwo.c: present A + present B; AMNI_WM_MOVE B to (40,150); runinto(idA, seq 1 3) + runinto(idB, seq 4 6) where runinto = pipe+fork+child(dup2+execve busybox)+parent(wait4+read+AMNI_WM_WRITE); bandrows per window; marker via fd 2 -> wmtwo-17 two-program-windows rA=3 rB=3. Vote: ship.

## Pathfinder
Two real programs, two windows, one desktop -- this is the visible proof that Amni-Core is a multi-process GUI OS, the direct line to browser + Claude Desktop + Steam all running as separate windows. The fork machinery (twice), exec, dup2, pipes, the multi-yield fix, and the WM all compose. Next: more windows, concurrent (not sequenced) streaming, or a real long-running program. Vote: ship; this is the multi-process desktop money shot.

## Verdict
UNANIMOUS: ship wmtwo-17 -- two console windows, each rendering a different fork+exec'd busybox program's output (seq 1 3 and seq 4 6), via two sequential cow2 fork+exec into separate pipes + AMNI_WM_WRITE, second window moved to be visible. NO kernel change -> zero regression risk; still run boot/qreg/suite + concurrent-fork + WM probes. The parent's marker goes via fd 2 (shared cow2 fd table).
