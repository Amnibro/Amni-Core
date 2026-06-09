# Guardian Council — Substrate S4b: preemptive scheduling (v2.50.0)

**Task:** Make the scheduler PREEMPTIVE — the timer ISR forcibly switches threads (no
voluntary yield). In the post-EBS `kgo` world where we own the IDT/timer/GDT.

- **Architect:** A dedicated preemptive timer ISR (`amni_sub_isr_timer_preempt`): EOI, push
  all 15 GP regs (fixed layout), `mov rsp→rcx` (frame top = arg1), align+shadow, call
  `amni_sub_preempt` (returns the NEXT thread's frame top in rax), `mov rax→rsp` (switch
  stacks WHILE in the ISR), pop 15, `iretq` → resumes a DIFFERENT thread. A fresh thread's
  stack is seeded by `amni_sub_seed_preempt` to EXACTLY mirror that layout: [15 zero regs][RIP
  =entry][CS=0x08][RFLAGS=0x202 IF=1][RSP=run_top][SS=0x10], so its first schedule resumes
  identically to a preempted one. main BECOMES thread A (its frame saved on first tick);
  threads B,C seeded fresh; round-robin every tick.
- **Sentinel:** The seed frame MUST match the ISR's push/pop layout byte-for-byte or it's an
  instant triple-fault — host-test the offsets. CS=0x08/SS=0x10 are valid only because the
  kgo takeover loaded OUR GDT, so this is a kgo-world (post-EBS) feature behind its own ONE-WAY
  `kgo2`/`ksched` command — normal boot + `substrate`/`schedtest` + boot_smoke untouched. EOI
  every tick (in the ISR, before the saves); interrupts stay off inside the gate so no nesting.
  If it faults, the screen goes black / serial stops — report exactly how far (did POST-EBS
  print? did any thread counter advance?).
- **Scholar:** Long-mode iretq always pops RIP/CS/RFLAGS/RSP/SS. Same-privilege (CPL0→0) push
  is still 5 qwords. RFLAGS 0x202 = IF set + reserved bit 1. The switch works because rsp is
  swapped between the ISR's prologue (push) and epilogue (pop+iretq), so the epilogue runs on a
  different thread's identical-shape frame.
- **Engineer:** 3 threads A/B/C each bump a per-thread counter + periodically draw "A:<n>"
  /"B:<m>"/"C:<k>" to the raw fb + serial. With preemption ON and NO thread yielding, all three
  counters advance — that's the proof the timer is time-slicing them. Host-test seed_preempt
  layout; verify live via `kgo2` screenshot (3 advancing counters) + serial interleave.
- **Pathfinder:** Preemptive multitasking = a real OS scheduler. After S4b: S5 the GPU (PM4
  ring; live dispatch needs real silicon).

**Verdict (5/5):** Build the preemptive timer ISR + seed_preempt + round-robin scheduler in a
one-way `kgo2`; host-test the frame layout, verify 3 advancing counters live in QEMU. Ship
v2.50.0. Honest: kgo-world only (one-way), no XMM save yet, switch-every-tick; if it faults say
how far.
