# Guardian Council — v3.149.0: busybox `ls --color` rendered live in a console window

**Question:** The 2D desktop mechanics are done. Make the desktop run a REAL tool — busybox `ls --color=always /` enumerating the actual filesystem and rendering its colored listing in a console window. Composes fork+exec + pipe + the ANSI console, on real program output rather than colored rectangles — without a kernel change.

## Architect
This is the realest output yet: `ls` reads the actual root directory (getdents) and writes a colored listing to stdout. Reuse the proven wmexec/wmansi data path: cow2 fork, child dup2(pipe,1) + execve("/bin/busybox", {busybox, ls, --color=always, /}), parent reads the pipe and AMNI_WM_WRITE the bytes into the console (which parses ANSI). The only open question is whether the OS's getdents path produces a real listing. **Vote: wire busybox ls through the existing console path; verify the listing renders.**

## Sentinel
Pure userspace → node/boot/claude safe (verify git clean). cow2 shares the fd table, so the child's dup2(pipe,1) leaks to the parent's fd 1 — the parent must print its marker via fd 2. Re-verify wmexec + wmansi (same path). **Vote: yes; marker via fd 2, re-verify the console probes.**

## Scholar
getdents64 (syscall 217) maps to sys_read on the directory fd in this OS. Whether busybox ls gets a usable dirent stream was unknown until tested — and it WORKS: ls produced 512 bytes of real listing (the root's entries) and the console rendered 6 rows. So directory enumeration is real, not stubbed. `--color=always` forces ANSI even over a pipe, exercising the v3.137 SGR parser on genuine tool output. **Vote: yes; getdents is real, the colored listing renders.**

## Engineer
wmls.c (cow2, modeled on wmexec): present a 160x120 console; pipe; fork; child dup2(pf[1],1) + execve busybox {busybox, ls, --color=always, /}; parent wait4 + read up to 512 bytes + AMNI_WM_WRITE; count rendered rows (non-background glyph pixels, since the listing is multi-colored). ok = window + pipe + reaped + n>0 + rows>=2. Marker wmls-17 + a screendump of the real listing. **Vote: yes.**

## Pathfinder
"The desktop runs `ls`" is a milestone a person recognizes instantly — it's reading the real filesystem and showing it, in color, in a window. That's the same exec+pipe+render path a terminal emulator uses for every command; bigger tools (a shell, a compiler, node's CLI) flow through the identical pipe. **Vote: yes — real tools on the desktop start here.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace busybox-ls-in-a-window. cow2 fork + execve busybox ls --color=always / + pipe + ANSI console; verified by 512 bytes of real listing rendered as 6 rows + a screenshot. No kernel change. Honest note: the pipe read takes the first 512-byte chunk of the listing (enough to fill the console); the capability — a real filesystem tool's colored output rendered in a desktop window — is the proven win.
