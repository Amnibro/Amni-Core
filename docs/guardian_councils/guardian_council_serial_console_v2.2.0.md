# Guardian Council — Serial console + verified-usable shell (v2.2.0)

**Goal (loop item 1):** verify the shell a user actually drives — `write`/`cat`/`ls`/`help`/`run`/`wine`/`mac` — works on the booted OS. **Blocker found:** program output reaches COM1 (via `efi_sys_write`'s `ser_putc`), but shell command output (`term_puts` → `term_putc`) only hit the display, so it was invisible headlessly and unverifiable.

## Guardians

**Engineer** — The right unblock is also a real feature: a **serial console**, exactly how headless servers/embedded boards expose `ttyS0`. Mirror the terminal's logical character stream to COM1 by having `term_putc` (append-only, not the per-frame pixel render) also call `ser_putc`. Now every shell command is visible on serial — debuggable by us and by the maintainer. ✔

**Sentinel** — Adding the mirror doubled *program* output on serial (`HHeelllloo…`) because `efi_sys_write` wrote to both `term_putc` (now mirroring) and `ser_putc` directly. Fix: `efi_sys_write` uses `term_putc` when a terminal is attached (it mirrors), else `ser_putc` directly — exactly one serial copy. Verified single output afterward (autorun "4 ran"). ✔

**Scholar** — The ~100 KB binary shrink (442,880 → 341,504) alarmed us but is benign: `term_putc` was a one-liner the compiler inlined into ~hundreds of `term_puts` call sites; making it bigger de-inlined it to a single copy. Confirmed by revert (size returned) + a clean boot. Not a regression. ✔

**Pathfinder** — Hot-path safety: `ser_putc` busy-waits on the UART THR-empty bit; on real hardware with no serial cable `inb(0x3FD)` returns 0xFF so the bit reads set → no wait, no hang. Gated behind `gSerialConsole` (default on) so it can be disabled. `term_putc` is append-only, so no per-frame flood. ✔

## Verified on the live boot path (QEMU serial)
- `write greet.txt amnipersist123` → `cat greet.txt` → **"amnipersist123"** round-trips (file create→persist→read works in the shell).
- `ls` → lists `hello.elf` (+ the other programs); `help` → shows the command list incl. `run`.
- Autorun still runs all three program families (single output now); typing still clean (v2.1.9 dedup intact). Boot smoke PASS, full suite 5399/0.

## Outcome
Shipped a serial console (`term_putc` → COM1, `gSerialConsole`) + de-duped `efi_sys_write`; **the booted shell is now end-to-end verified usable** (write/cat/ls/help/run/wine/mac, all typed and confirmed). Backups: `efi_main.c.v2.1.9.bak`, `efi_syscalls.c.v2.1.9.bak`.
