# Guardian Council — v3.137.0: ANSI escape parsing (a real program's colors)

Question: a real program emits ANSI SGR color escapes (\x1b[31m...) — make the console parse them and render the colors, so a program's OWN colors show up (ls --color, compilers, Claude Code).

## Architect
AMNI_WM_WRITE already feeds a real program's stdout into the console (v3.134) and the console has per-line color (v3.136). The missing piece is parsing: efi_wm_write should strip ANSI CSI SGR sequences (ESC [ <params> m) from the byte stream, map the color param (30-37 fg, 0/39 reset) to the current color, and apply it to subsequent lines. Plain text (no ESC) passes through unchanged. Vote: add an ANSI parser to efi_wm_write.

## Sentinel
efi_wm_write is used by EVERY WRITE-based console (wmpipe, wmstream, wmexec, wmtwo). The parser MUST be behavior-identical for plain text: accumulate chars into a line buffer, push on \n via wm_pushline (which still WRAPS long lines — the accumulator is 80 wide so wrapping is preserved). Re-verify all of them. Back up efi_syscalls.c (from committed v3.136). Vote: SAFE if all WRITE consoles stay green (they did: wmpipe rows=6, wmstream got=6 rows=6, wmexec n=12 rows=6, wmtwo rA=3 rB=3).

## Scholar
Verify with a REAL program's ANSI output, not a fabricated buffer. ansiout.c (a separate ET_EXEC) writes "\033[31mERR\n\033[32mOK\n\033[34mINFO\n" to stdout. wmansi forks + has the child dup2 a pipe onto fd 1 + execve /ansiout; the parent drains the pipe and AMNI_WM_WRITEs the raw bytes (escapes included) into the console. Per-row exact-color readback: red in row 0 (ERR), green in row 1 (OK), blue in row 2 (INFO) -> r=61 g=33 b=26. The screenshot shows ERR red, OK green, INFO blue. Vote: real-program + per-row color readback.

## Engineer
ansi_col(c) maps 30-37 + default. efi_wm_write: cur=fg; scan buf; on ESC '[' parse params (digits, ';' separated; 0 or 30-39 set cur=ansi_col) up to 'm', skip the sequence; on '\n' wm_pushline(g_ansiln, ll, cur); else accumulate into g_ansiln (cap 79). wmansi.c (cow2): present console; pipe; fork; child dup2(pf[1],1)+execve("/ansiout"); parent wait4+read+AMNI_WM_WRITE; bandc per row; marker via fd 2. Vote: ship.

## Pathfinder
This is real terminal-emulator color: a program's standard ANSI codes rendered by Amni-Core's terminal. It's exactly what a browser's dev tools, a compiler, or Claude Code's colored CLI output emit. The per-character color (mid-line changes) is a future refinement; per-line/per-run color covers the common case. Vote: ship; per-char ANSI + more SGR (bold, bg) later.

## Verdict
UNANIMOUS: add an ANSI SGR parser to efi_wm_write (strip ESC[...m, map 30-37/0/39 to color, plain text unchanged) + ansiout (emits ANSI) + wmansi (fork+exec it, render). Verify wmansi-17 (real program's ANSI colors, per-row readback) + a screenshot + NO regression across all WRITE consoles + boot/node/fork/TLS/claude + qreg + suite.
