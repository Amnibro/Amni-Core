# Guardian Council — Substrate S2: a timer through our own IDT (v2.47.0)

**Task:** Program the legacy PIT+PIC so a real hardware IRQ0 fires periodically through OUR
IDT into OUR timer ISR (bumps a tick counter + EOI) — the scheduler heartbeat. Reversible.

- **Architect:** Reuse the S0b IDT machinery (factor `build_our_idt` shared by the INT3 and
  timer probes). Add a timer ISR stub (`amni_sub_isr_timer`) to the module-level asm next to
  isr_bp/_def: save volatiles+rbx, 16-align+shadow, call a C dispatch that bumps `g_sub_tick`,
  send EOI (`out 0x20,$0x20`), iretq. Remap the PIC to 0x20-0x2F (our vectors), program PIT
  channel 0 mode 2 (rate generator) ~1000Hz, unmask ONLY IRQ0, `sti`, spin until ticks≥3 or a
  bounded timeout, then tear down.
- **Sentinel:** Real hardware IRQs now vector through OUR IDT while armed — so unmask ONLY
  IRQ0 (master mask 0xFE, slave 0xFF); every other vector still points at a present stub
  (isr_def) so a stray can't triple-fault. Keep it REVERSIBLE: save the PIC masks, cli, do the
  test, then mask everything (0xFF/0xFF), restore the firmware IDT, restore the saved masks,
  sti. UEFI runs its own timing off the APIC/HPET and keeps the legacy PIC masked, so this
  doesn't disturb firmware timekeeping — verify the shell stays responsive after. No stall_ms
  dependency in ksubstrate.c: spin on the volatile tick with a `pause` + a bounded iteration
  cap (success exits in ~3ms at 1000Hz; failure times out sub-second).
- **Scholar:** 8259 ICW init: ICW1=0x11 (both), ICW2 offsets 0x20/0x28, ICW3 0x04/0x02,
  ICW4=0x01 (8086). PIT: command 0x34 (ch0, lo/hi, mode 2, binary), divisor=1193182/hz to
  port 0x40 (lo then hi). EOI = 0x20 to port 0x20.
- **Engineer:** Host-test the pure `amni_sub_pit_divisor(hz)` (1193182/hz). Verify LIVE in
  QEMU: extend `substrate` with an S2 stage printing "PIT+PIC armed, IRQ0->vector 0x20, ticks
  =<N> => TIMER VERIFIED". The tick count > 0 proves our handler fired on real IRQs; the shell
  returning proves clean teardown.
- **Pathfinder:** A timer through our IDT is the heartbeat S4's scheduler will run on. After
  S2: S3 = the one-way ExitBootServices survival (gated behind a SEPARATE `kgo`/`takeover`
  command so the reversible probes + normal OS stay safe).

**Verdict (5/5):** Wire PIT+PIC IRQ0 through our IDT to a tick-counting ISR, reversibly,
behind the command; host-test the divisor, verify live in QEMU. Ship v2.47.0 (skip 2.46 — has
a 6). Honest that it's reversible (still under firmware) and only IRQ0 is wired.
