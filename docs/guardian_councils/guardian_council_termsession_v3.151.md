# Guardian Council — v3.151.0: a terminal session — multiple shell commands, one scrolling console

**Question:** v3.150 ran one shell script in a window. Make it a SESSION: run several commands in sequence, each shown as a `$ cmd` prompt line followed by its output, all scrolling into one console — a transcript, the realest terminal yet. Without a kernel change.

## Architect
A "terminal" loop in userspace: for each command, write a `$ cmd` prompt line into the console, fork+exec `busybox sh -c "<cmd>"`, read its stdout, write the output into the SAME console (which scrolls). Reuse the proven wmsh path per command; the console's scroll ring (v3.126) builds the transcript. **Vote: a per-command run loop into one scrolling console.**

## Sentinel
Pure userspace → node/boot/claude safe (verify git clean). Each command is its own cow2 child; cow2 supports up to 8 children per run (g_lx_cow2_n increments, never resets) — three commands is well within bounds. Each child's dup2(pipe,1) clobbers the parent's fd 1 (shared table), but the parent renders via the AMNI_WM_WRITE ioctl (on the fb fd) and prints its marker via fd 2 — both unaffected. **Vote: yes; ≤8 commands per run, marker via fd 2.**

## Scholar
The transcript proves a session, not a one-shot: three commands (`echo hello-amni`, `echo $((6 + 11))`, `echo bye-zz77`) produce six console lines (prompt+output ×3), and the middle one exercises real shell arithmetic ($((6+11)) → 17). Verification both counts rendered rows (6) AND scans the LAST command's output for "zz77" — so the marker only passes if the session ran all the way through. **Vote: yes; rows + last-output substring prove the full session ran.**

## Engineer
termsession.c (cow2): present a 160x120 console; `runcmd(cmd)` writes `"$ "+cmd+"\n"` via AMNI_WM_WRITE, then pipe + fork + child dup2(pf[1],1)+execve busybox sh -c cmd, parent wait4 + read + AMNI_WM_WRITE the output. Call it for three commands. ok = console + rows>=5 + last output contains "zz77". Marker termsession-17 + a screendump of the transcript. **Vote: yes.**

## Pathfinder
A scrolling transcript of `$ command` / output is what every person pictures when they think "terminal". With the shell interpreting commands and a session accumulating in one window, Amni-Core has a recognizable terminal — the surface a developer (or Claude Code) would actually use. Live keystrokes are the remaining polish; the session itself is real. **Vote: yes — the terminal is recognizable now.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace terminal session. Three `busybox sh -c` commands run in sequence, each as a `$ cmd` prompt + output scrolling into one console; verified by 6 rendered rows + the final command's "zz77" output + a screenshot. No kernel change. Honest note: the commands are a fixed scripted sequence (not typed live); the session — multiple commands, one scrolling transcript — is the proven capability, with live keystrokes the follow-on.
