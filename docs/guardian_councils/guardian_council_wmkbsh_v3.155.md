# Guardian Council — v3.155.0: a real-keyboard terminal (type on a physical keyboard, run commands)

**Question:** v3.154 delivered physical key scancodes to /dev/input; v3.153 ran a typed REPL on injected ASCII. Compose them: a terminal that reads REAL keyboard scancodes, maps set-1 → ASCII, accumulates the command line, and runs it via busybox sh on Enter. The full interactive terminal driven by hardware. Without a kernel change.

## Architect
All the pieces exist: the PS/2 poll (v3.154) puts raw set-1 scancodes into g_inring; the REPL loop (v3.153) accumulates+echoes+runs. The only new bit is a set-1 scancode→ASCII table in userspace. The terminal reads /dev/input, maps each press through the table, echoes the char, and on Enter (0x1C → '\n') runs the line. **Vote: a userspace set-1 map bridging v3.154 keys to the v3.153 REPL.**

## Sentinel
Pure userspace → node/boot/input safe (verify git clean + the keyboard/REPL probes). No kernel touch; the map is a static array indexed by scancode. The /dev/input open pushes a synthetic (1,30,1) — drain it before the loop. **Vote: yes; new program, drain the synthetic, re-verify wmkey/wmrepl2.**

## Scholar
Set-1 make codes are stable and table-mappable: a=0x1E, e=0x12, c=0x2E, h=0x23, o=0x18, space=0x39, z=0x2C, q=0x10, 4=0x05, 2=0x03, Enter=0x1C. Typing `echo zq42` (9 keys) + Enter must accumulate a 9-char line AND the sh output must contain "zq42" — so the marker only passes if real keys mapped correctly AND the typed command ran. The keys arrive via QEMU's PS/2 controller (real scancode path), so this is genuine hardware-to-shell. **Vote: yes; the map + output check prove the full path.**

## Engineer
wmkbsh.c (cow2): static `KMAP[64]` (designated initializers, set-1 → ASCII); present a console; open /dev/input; drain the synthetic; write `$ `; busy-read /dev/input — for each EV_KEY press, map scancode→char; on '\n' run the line via fork + execve busybox sh -c lbuf + render, else append+echo. The runner sends `sendkey e c h o spc z q 4 2 ret` via the QEMU monitor while wmkbsh polls. ok = console + input fd + Enter handled + line>=7 + output contains "zq42". Marker wmkbsh-17 + a screendump of the typed command and its output. **Vote: yes.**

## Pathfinder
Type a command on a real keyboard, see it echo, press Enter, watch it run — that is a complete terminal, the whole loop from hardware to shell to screen. This caps the terminal story Amni-Core has been building since v3.150; from here a real keyboard driver feeding g_inring at boot makes it work on bare metal. **Vote: yes — the interactive terminal is whole.**

## Verdict
**Unanimous (5/5):** ship the real-keyboard terminal. A userspace set-1 scancode→ASCII map turns physical keystrokes (via QEMU's PS/2 controller, v3.154 poll) into an accumulated command line that runs through busybox sh on Enter; verified by typing `echo zq42` (9 keys) and the "zq42" output + a screenshot. No kernel change. Honest note: keys are sent via QEMU's hardware keyboard controller (a real PS/2 scancode path); a keyboard driver feeding g_inring at boot is the remaining bare-metal piece.
