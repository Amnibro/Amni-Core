# Guardian Council — v3.150.0: the real busybox shell runs a script in a window

**Question:** v3.149 ran `ls` on the desktop. Go bigger: run the REAL busybox `sh` interpreting a script — a for-loop with variable expansion — and render its output in a console window. The shell, not just a single tool. Without a kernel change.

## Architect
busybox `sh -c "<script>"` runs the actual ash interpreter: it parses and executes a full command line (loops, variable expansion, sequencing) — a genuine shell, not an exec of one program. Reuse the robust wmls/wmexec path: cow2 fork, child dup2(pout[1],1) + execve("/bin/busybox", {busybox, sh, -c, script}), parent reads the pipe and renders. **Vote: sh -c through the proven single-stdout-pipe path.**

## Sentinel
Pure userspace → node/boot/claude safe (verify git clean). The first attempt fed the script via a stdin pipe; busybox ash blocked on its stdin (it expects a real EOF/TTY) and produced nothing (n=0) — a precise, honest dead end. Switching to `sh -c` (the script as argv) removed the stdin dependency entirely and worked. cow2 shares the fd table so the parent's marker goes via fd 2. **Vote: yes; sh -c, marker via fd 2, re-verify the console probes.**

## Scholar
The script `echo START17; for i in a b c; do echo row-$i; done; echo end99` exercises real shell features: command sequencing (;), a `for` loop, and `$i` variable expansion. The verification both counts rendered rows (5) AND scans the captured bytes for the literal "end99" — so the marker only passes if the shell ran the loop AND reached the final echo. That's proof the interpreter executed the whole script, not just the first command. **Vote: yes; the substring + row checks prove genuine interpretation.**

## Engineer
wmsh.c (cow2, modeled on wmls): present a 160x120 console; pipe; fork; child dup2(pf[1],1) + execve busybox {busybox, sh, -c, CMD}; parent wait4 + read 512 bytes + AMNI_WM_WRITE; rows = white-glyph bands; hasend = bytes contain "end99". ok = window + reaped + n>0 + rows>=4 + hasend. Marker wmsh-17 + a screendump of the script's output. **Vote: yes.**

## Pathfinder
"The real shell runs a loop in a window" is the terminal-emulator core: a command line goes in, the interpreter executes it, output renders. From here a keyboard-driven REPL is wiring (read keys → feed sh → render); the hard part — the shell actually interpreting commands and rendering — is done. **Vote: yes — the shell is alive on the desktop.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace busybox-sh-script-in-a-window. cow2 fork + execve busybox sh -c "<for-loop script>" + pipe + the ANSI console; verified by 5 rendered rows + the "end99" substring + a screenshot. No kernel change. Honest note: the script is passed via `-c` (argv), not typed live — the stdin-pipe path made ash block, so live-keystroke input is a follow-on; this iteration proves the shell genuinely interprets a script and renders its output.
