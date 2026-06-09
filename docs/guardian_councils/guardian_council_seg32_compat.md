# Guardian Council — 32-bit compatibility-mode execution (v2.21.0)

**Task:** Actually execute i386 code from Amni-Core's 64-bit long mode — the
foundation for running PE32 binaries.

- **Architect:** Don't replace the firmware GDT (selectors would dangle) — build a
  *superset*: copy it, append a 32-bit code + data descriptor. Far-jmp (not call)
  both ways → no return-frame size mismatch, no stack switch.
- **Sentinel:** This pokes the CPU's segment machinery inside boot services — mask
  interrupts (`cli`/`sti`), restore the original GDT after, and make it OPT-IN (a
  shell command, never autorun) so a fault can't break boot. Gate on kernel<4GB so
  the 64-bit landing pad is reachable by a 32-bit offset. Sub-4GB-allocate the
  segments. NEVER fake the result — print the recovered sentinel or the failure.
- **Scholar:** The descriptor + stub byte encodings are correctness-critical and
  deterministic → unit-test them on the host (flat 32-bit code = `FF FF 00 00 00 9A
  CF 00`). The live transition can only be QEMU-verified.
- **Engineer:** One `seg32probe` command: print the real segment environment
  (GDTR/CS/kernel addr), then attempt the transition writing a sentinel via 32-bit
  code, recover + verify it. A controlled probe, exactly as asked.
- **Pathfinder:** This proves the transition. PE32 *execution* still needs stdcall
  32→64 trampolines wired into the 32-bit IAT + sub-4GB image load — the next rung,
  now unblocked.

**Verdict (5/5):** Build `seg32.c` (host-tested encoders + live probe), add
`seg32probe`, verify host + QEMU. Ship v2.21.0. Honest about remaining trampoline work.
