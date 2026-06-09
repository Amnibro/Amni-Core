# Guardian Council — Substrate S0b: own the IDT + catch a trap (v2.44.0)

**Task:** Build our OWN IDT, install it reversibly while still under firmware, and prove a
real CPU trap (INT3 / #BP) is caught by OUR interrupt handler and cleanly resumed.

- **Architect:** Mirror the S0a discipline: file-scope NON-static globals for the asm-
  referenced IDTR images + RIP-relative `lidt`, sidt-save/lidt-restore + cli/sti around the
  swap. Pure `amni_sub_make_idt_gate` (host-testable) encodes the 16-byte 64-bit interrupt
  gate. The ISR is a module-level asm stub (clang integrated-as supports top-level asm):
  save the MS-x64 volatile regs (rax/rcx/rdx/r8-r11) + rbx, 16-align the stack, 32-byte
  shadow space, call a tiny C dispatch, restore, `iretq`.
- **Sentinel:** Keep it REVERSIBLE + low-blast-radius. cli the whole time; point ALL 256
  gates at a present handler (default stub) so a stray vector can't triple-fault, with vec 3
  → the BP stub. Trigger ONLY `int3` (no error code, trap-resumes to the next instruction),
  so the no-error-code iretq frame is correct. The C dispatch must NOT cross into efi_main's
  static serial fns — instead bump a volatile counter + record the vector; the command reads
  them after. Restore firmware IDTR + sti before returning. boot_smoke path never runs it.
- **Scholar:** 64-bit interrupt gate = offset(lo16,mid16,hi32) + selector(current CS) + IST0
  + type 0x8E (present, DPL0, 64-bit interrupt gate). Long-mode interrupts always push
  SS:RSP:RFLAGS:CS:RIP; iretq pops them. INT3 (0xCC) is the dedicated breakpoint, resumes to
  the instruction after it — perfect for a "caught + resumed" proof.
- **Engineer:** Host-test the gate encoding (offset split, selector, type, IST). Verify LIVE
  in QEMU via the extended `substrate` command: after `int3`, the counter==1 and vec==3 =>
  "TRAP vec=3 caught by OUR ISR", and the shell returns (proves iretq resume + IDT restore).
  Reuse module-level asm; if clang top-level asm is fussy, fall back to runtime stub emission
  (seg32_encode_stub style).
- **Pathfinder:** With GDT (S0a) + IDT (S0b) ours, we own the descriptor tables. Next S1 =
  own paging (CR3), S2 = timer ticks via our IDT, S3 = ExitBootServices survival.

**Verdict (5/5):** Own the IDT + catch INT3 in our handler, reversibly, behind the command;
host-test the gate encoding, verify live in QEMU. Ship v2.44.0. Honest that it's reversible
(still under firmware) and only INT3 is exercised (error-code vectors not yet handled).
