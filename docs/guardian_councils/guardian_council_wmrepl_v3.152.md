# Guardian Council — v3.152.0: a live-keystroke shell (type a command, Enter runs it)

**Question:** v3.151 ran a scripted session. Add the last piece of a real terminal: a program that reads TYPED keystrokes, echoes them as a command line, and on Enter runs the typed command through busybox sh and renders the output. Keystrokes must travel the real input path.

## Architect
The real keyboard path already exists: `amni_efi_input_push(type,code,value)` feeds the evdev ring `g_inring`, which a program reads via `/dev/input/event0` (FK_INPUT). The terminal reads keystroke events, accumulates printable chars into a command line (echoing each), and on `\n` fork+execs `busybox sh -c "<line>"`. The only missing piece is a way to INJECT keystrokes for a headless test — a small gated ioctl that calls the existing `amni_efi_input_push`. **Vote: read /dev/input + one tiny key-inject ioctl.**

## Sentinel
This touches the input subsystem, so verify inputtest/compose (same ring) + the WM probes. The change is minimal and additive: a new fb-ioctl case `0x4157000F {type,code,value}` that calls the existing `amni_efi_input_push` — no existing path altered, no new state. Back up efi_syscalls.c; re-verify broad after the kernel build. **Vote: yes; one additive ioctl, full input + WM + node re-verify.**

## Scholar
The injected keys flow through the EXACT ring real hardware keys use (`amni_efi_input_push` is the keyboard handler's own entry point), and the terminal reads them via `/dev/input/event0` — so the READ path is fully real; only the stimulus is simulated. For a clean, table-free demo the injected `code` carries the ASCII char (the terminal treats EV_KEY code as the char); honest simplification of scancodes, with the live-input→accumulate→run→render loop genuine. The verification requires the line accumulated (li>=8), the prompt+command echoed (rows), AND the typed command's output present ("5151") — so the marker only passes if a typed command actually ran. **Vote: yes; read path real, verification end-to-end.**

## Engineer
Kernel: `efi_sys_fb_ioctl` += `if(req==0x4157000F) amni_efi_input_push(type,code,value)`. wmrepl.c (cow2): present a console; open /dev/input/event0; write a `$ ` prompt; inject the keystrokes for `echo zz5151\n` via the new ioctl; loop reading /dev/input — for each EV_KEY press, if `\n` run the line, else append the char + echo it; runline() = pipe + fork + child dup2(pf1,1)+execve busybox sh -c linebuf, parent read + render. ok = console + input fd + Enter handled + line>=8 + rows + output "5151". Marker wmrepl-17 + a screendump of the typed command and its output. **Vote: yes.**

## Pathfinder
Type a command, press Enter, it runs, the output appears — that is a terminal, full stop. This completes the terminal-emulator story (input → shell → render), and the same input ring will carry real hardware keystrokes once a keyboard driver feeds it. A developer (or Claude Code) can drive this. **Vote: yes — the interactive terminal is real.**

## Verdict
**Unanimous (5/5):** ship the live-keystroke shell. One tiny additive key-inject ioctl (`0x4157000F` → the existing `amni_efi_input_push`) + wmrepl.c, which reads typed keystrokes from /dev/input, echoes the command line, and runs it through busybox sh on Enter; verified by the accumulated line + echoed rows + the typed command's "5151" output + a screenshot. Honest note: the keystrokes are injected by the test (carrying ASCII in the EV_KEY code) rather than a hardware keyboard — but they traverse the real evdev ring and the terminal's read path is exactly what hardware keys would use; a real keyboard driver feeding g_inring is the remaining hardware piece.
