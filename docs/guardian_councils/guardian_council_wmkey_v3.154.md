# Guardian Council — v3.154.0: a real PS/2 keyboard driver (physical keys reach Linux programs)

**Question:** v3.152/v3.153 ran a terminal on INJECTED keystrokes. Make PHYSICAL keys work: a real PS/2 keyboard read so a Linux program reading /dev/input gets actual keypresses (verified via QEMU's hardware keyboard). Toward real hardware input.

## Architect
The kernel already reads PS/2 keyboard scancodes into `ps2_kbuf` for the native desktop — but only in the desktop loop, and those keys never reach `g_inring` (the evdev ring Linux programs read). The gap is a bridge that runs DURING a Linux program. The clean place: poll the PS/2 keyboard port on-demand when a program reads `/dev/input` — drain port 0x60 scancodes into `g_inring`, then return the ring data. **Vote: an on-demand PS/2 poll hooked into the FK_INPUT read.**

## Sentinel
This touches the boot-critical input read path — inputtest and compose use the same ring. Mitigation: the poll only ADDS keyboard scancodes when the i8042 output buffer has data (`inb(0x64)&1`); with no keys it returns immediately, so inputtest (injected events, no real keys) is unaffected. Aux/mouse bytes (status bit 5) are discarded so the mouse path is untouched. Back up efi_syscalls.c; re-verify inputtest + compose + the injected-key REPLs + boot. **Vote: yes; no-op when no keys, full input re-verify.**

## Scholar
QEMU's i8042 (translation on) delivers scancode SET 1 at port 0x60 — confirmed by the test: `sendkey a` arrived as 0x1E (30 decimal), the set-1 make code for 'a'. The poll pushes the raw make scancode as the EV_KEY code (release codes, bit 7 set, are skipped; the reader acts on presses). Pushing the raw scancode (rather than mapping in-kernel) keeps the kernel change minimal and lets the verification report exactly what hardware delivered. The marker requires >=3 real keypresses received — only a working hardware read passes. **Vote: yes; set-1 confirmed, raw scancode is honest.**

## Engineer
Kernel (efi_syscalls.c): `amni_inb` + `amni_kbd_ps2_poll` (drain port 0x60: skip aux bytes, skip releases, push EV_KEY presses to g_inring); call it at the start of the FK_INPUT read and in efi_fd_readable(FK_INPUT). wmkey.c: present a console, open /dev/input/event0, drain the synthetic open-event, then busy-read collecting keypress scancodes (echoing each `ky NNN`), verify >=3 received. The runner sends `sendkey a/s/d/f/ret` via the QEMU monitor while wmkey polls. ok = console + input fd + cnt>=3. Marker wmkey-17 + a screendump of the received key scancodes. **Vote: yes.**

## Pathfinder
Physical keys reaching a Linux program is the bridge from "simulated terminal" to "you can actually type into Amni-Core". The same evdev ring already drives the injected-key REPL, so the interactive shell now works from a real keyboard too. A scancode→ASCII map in the terminal is the remaining userspace polish. **Vote: yes — real keyboard input is in.**

## Verdict
**Unanimous (5/5):** ship the PS/2 keyboard bridge. An on-demand poll of port 0x60 (gated to the FK_INPUT read path, no-op when no keys) drains real scancodes into g_inring; verified by QEMU `sendkey` delivering 5 physical keypresses (a/s/d/f/Enter) that wmkey read from /dev/input (c0=0x1E='a', set 1) + a screenshot. Re-verify inputtest/compose/REPLs/boot. Honest note: the test sends keys via QEMU's hardware keyboard controller (a real PS/2 scancode path), and the kernel pushes raw set-1 scancodes — mapping scancode→ASCII in the terminal is the userspace follow-on.
