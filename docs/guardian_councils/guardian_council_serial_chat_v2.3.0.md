# Guardian Council — Serial RX / two-way chat channel (v2.3.0)

**Problem:** the maintainer can't communicate with Claude from inside the booted OS, and VM mice don't deliver buttons. We already mirror the terminal to COM1 (TX). Add COM1 **receive** so the serial line is bidirectional: Claude (or any serial peer) can type into Amni-Core, and the OS's output already streams back.

## Proposals

- **Architect:** Treat COM1 RX as just another keyboard. The OS already has a `kb_buf` ring that `kb_read` drains *before* UEFI ConIn. Push received bytes into that ring → serial input flows through the entire shell/terminal pipeline with zero new code paths. No new subsystem, no exit-boot-services. **Lowest surface area.**
- **Sentinel:** Guard the RX poll against a floating ISA bus — on real hardware with no UART, `inb(0x3FD)` reads `0xFF`, so bit0 (data-ready) is stuck high and we'd inject garbage. Require `LSR != 0xFF` before believing data-ready, and cap reads/frame. Gate on `gSerialConsole`.
- **Scholar:** RFC/8250 UART: LSR @ 0x3FD bit0 = Data Ready, RBR @ 0x3F8 = received byte. Map `\r`→Enter (unicode 0x0D, matches existing CR handling), `\n`→ignore (CRLF), 0x7F/0x08→Backspace, 0x1B→ESC scancode, printable 0x20–0x7E→unicode. Identical to how `kb_poll` fills the ring.
- **Engineer:** Bound the per-frame drain (`limit=64`) so a flood can't stall the frame loop; ring is depth-32 so a long pasted line meters out one key/frame — fine. No allocation, no blocking reads.
- **Pathfinder:** This is the highest-leverage fix for the maintainer's actual ask ("I can't chat with you in amni-core"). It *also* makes the autonomous loop able to drive+verify the booted shell directly over serial (no brittle QEMU keystroke injection). Ship it.

## Verdict — UNANIMOUS

Add `ser_rx_poll()`: drain COM1 RX (guarded by `LSR!=0xFF && DR` and `gSerialConsole`, `limit=64`), translate bytes to `efi_input_key_t`, push into the existing `kb_buf` ring. Call once per frame next to `kb_poll()`. No changes to boot/file paths. Verify by connecting a serial peer and typing a shell command, asserting its output returns on TX.
