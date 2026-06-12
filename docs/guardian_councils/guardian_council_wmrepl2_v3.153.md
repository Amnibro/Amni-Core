# Guardian Council — v3.153.0: a multi-command live REPL (type+run several commands in one session)

**Question:** v3.152 typed and ran ONE command. Make it a session: type cmd1↵ cmd2↵ cmd3↵ — several typed commands run in sequence, each echoed and executed, building a scrolling transcript. Without a kernel change.

## Architect
Loop the v3.152 read→accumulate→run→render cycle once per command: write the `$ ` prompt, inject the command's keystrokes + Enter, read /dev/input until Enter (echoing each char), then run the line via busybox sh and render the output. Three commands → one scrolling session. Each command is its own cow2 child — three is within the cow2 8-children-per-run bound. **Vote: loop the REPL cycle, ≤8 commands.**

## Sentinel
Pure userspace → node/boot/input safe (verify git clean + inputtest). wmrepl (v3.152) stays untouched as a stable probe; this is a NEW program. The cow2 child cap (8) means a session can run at most 8 commands before forks fail — documented; three is safe. **Vote: yes; new program, wmrepl unchanged, cap noted.**

## Scholar
The input ring `g_inring` holds 31 usable slots. The first attempt injected press+release per key, so `echo $((6 + 11))` (16 chars +Enter = 17 keys) became 34 events — overflowing the ring, dropping its Enter, so that command never ran (ran=2, a clean diagnostic). Since the reader only acts on EV_KEY presses, the release events are pure overhead — dropping them halves the event count (17 events < 31) and all three commands run. An honest ring-capacity find. **Vote: yes; press-only injection fits the ring.**

## Engineer
wmrepl2.c (cow2): present a console; open /dev/input/event0; `sescmd(cmd)` resets the line buffer, writes `$ `, injects the command's keystrokes (press only) + Enter, reads /dev/input until the Enter press (echoing printable chars), then runline() forks + execve busybox sh -c linebuf + reads + renders. Run three commands; ok = console + input fd + all three ran (ran==3) + transcript rows + the last command's "bye7" output. Marker wmrepl2-17 + a screendump of the session. **Vote: yes.**

## Pathfinder
A scrolling session where you type command after command and each runs is exactly a working shell — the thing a person sits in to do real work. With this, Amni-Core's terminal isn't a one-shot demo; it's a session you keep using. The cap (8 commands/run) is a cow2 limit, not a terminal limit, and lifts when the page-table pool grows. **Vote: yes — a usable shell session.**

## Verdict
**Unanimous (5/5):** ship the multi-command live REPL. Loop the type→Enter→run→render cycle three times into one scrolling console; verified by all three commands running (ran=3) + the transcript rows + the final "bye7" output + a screenshot. No kernel change. Honest notes: the keystrokes are injected by the test (press-only, ASCII in the EV_KEY code) and a session is capped at the cow2 8-children-per-run bound; the multi-command session itself is the proven capability.
