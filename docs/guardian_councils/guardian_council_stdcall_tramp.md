# Guardian Council — stdcall 32→64 trampoline (v2.22.0)

**Task:** Prove the trampoline a PE32 IAT needs — 32-bit code calls a 64-bit C
handler with stdcall stack args and gets the result back.

- **Architect:** Reuse v2.21's proven orchestrator (`seg32_probe`) to enter 32-bit;
  the new piece is the trampoline trio (32-bit caller, 32-bit tramp stub, 64-bit
  dispatcher) + four far-pointers, all hand-encoded in a sub-4GB page.
- **Sentinel:** Two compat-mode CPU subtleties: (1) `mov esp,imm32` does NOT
  zero-extend RSP in compat mode (only in 64-bit mode) → dispatcher must `mov esp,esp`
  before using `[rsp+...]`; (2) the trampoline switches stacks, so the orchestrator
  must save/restore its own RSP (callee-saved `rbx`, survives the C call). Align the
  stack (16B + shadow) before the C call. Opt-in command; never faked.
- **Scholar:** The handler computes `(arg1<<8)|arg2` so a correct result (`0x1107`)
  proves BOTH args arrived via the stack AND the C function composed them — not a
  coincidence.
- **Engineer:** Host-test every trampoline byte (opcodes, rel32, far-pointers); the
  live cross-mode run is QEMU-verified via `tramp32probe`.
- **Pathfinder:** This is the last unproven primitive before real PE32 execution —
  next iteration wires one trampoline per import into the 32-bit IAT + loads the
  image/stack sub-4GB + far-jmps the entry.

**Verdict (5/5):** Extend `seg32.c` (emit_tramp + run_tramp_probe), host-test the
encoder, add `tramp32probe`, verify live. First run hung → diagnosed 2 CPU bugs →
fixed → verified. Ship v2.22.0.
