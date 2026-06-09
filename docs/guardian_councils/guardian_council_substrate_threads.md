# Guardian Council — Substrate S4a: cooperative threads (v2.49.0)

**Task:** First scheduler step — two kernel threads on their own stacks that voluntarily
yield to each other via a context switch, proving multitasking. Reversible, under firmware.

- **Architect:** Classic cooperative switch: `amni_sub_switch(uint64_t* save_to, uint64_t
  load_from)` (module asm, MS x64 rcx/rdx) pushes the 8 GP callee-saved regs, saves rsp to
  *save_to, loads load_from, pops them, `ret`. `amni_sub_seed_stack` pre-seeds a fresh thread
  stack with [8 zero regs][ret=entry] so the first switch "returns" into the thread entry, with
  the entry rsp ≡ 8 mod 16 (MS x64 call alignment). A tiny demo (main + thread A + thread B)
  round-robins via `yield_to`, each appends "A<i>"/"B<i>" to a log — the interleave A0 B0 A1
  B1 … proves two contexts time-share one CPU.
- **Sentinel:** Do this REVERSIBLY under boot services in a `schedtest` command (pure stack
  swapping touches NO firmware state — GDT/IDT/CR3/PIC untouched), so it returns to the shell
  cleanly and boot_smoke is unaffected — much safer than testing inside the one-way kgo.
  HONEST footgun: we save GP callee-saved but NOT XMM6-15 (also callee-saved in MS x64) — fine
  for simple integer thread fns that keep no live XMM across a yield; note it (real threads
  need XMM save before they do FP across yields).
- **Scholar:** A seeded stack for a not-yet-run thread = the exact image the switch's
  pop-sequence + ret expects: lowest = r15 … rbx (pop order), then the return address (the
  thread entry). 16-byte alignment so entry sees rsp≡8 mod16.
- **Engineer:** Host-test `amni_sub_seed_stack` (the pure seeding: 8 zero slots, entry at the
  ret slot, returned rsp 16-aligned + correctly offset). Verify the live cooperative interleave
  in QEMU via `schedtest` (serial + on-screen "A0 B0 A1 B1 …") → screenshot.
- **Pathfinder:** Cooperative switch is the mechanism; S4b makes it PREEMPTIVE by calling the
  scheduler from the timer ISR (swapping the iretq frame's stack) in the post-EBS kgo world.
  Then S5 the GPU.

**Verdict (5/5):** Build the cooperative context switch + seed_stack + a 2-thread interleave
demo behind `schedtest`, reversible under firmware; host-test the seeding, verify the live
interleave in QEMU. Ship v2.49.0. Honest: cooperative (not yet preemptive), no XMM save yet.
