# Checklist — Substrate S4a: cooperative threads v2.49.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.49.0.bak
- [x] ksubstrate.h: amni_kthread_t {uint64_t rsp}; decls amni_sub_seed_stack, amni_sub_switch,
      amni_sub_sched_demo
- [x] ksubstrate.c: g_stack_a/b[16384] aligned 16; amni_sub_seed_stack (8 zero regs + ret=entry,
      rsp 16-aligned -> entry sees rsp%16==8); module-asm amni_sub_switch (push 8 GP callee-saved,
      save rsp->*rcx, load rsp<-rdx, pop, ret); demo g_kt[3]/g_cur/g_sched_log/sched_emit/yield_to/
      thread_a/b (5 iters, interleave, last yields to main)/amni_sub_sched_demo
- [x] efi_main.c: `schedtest` command -> amni_sub_sched_demo, print interleave term+serial, VERIFIED
- [x] test_ksubstrate.c: amni_sub_seed_stack test (zeros, entry at ret slot, rsp aligned + bounds)
- [x] host-verify test_ksubstrate (22/22)
- [x] build_all OK (BOOTX64.EFI 551936 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal path unchanged; schedtest never auto-run)
- [x] VERIFIED LIVE: qshot_serial `schedtest` -> interleave "A0 B0 A1 B1 A2 B2 A3 B3 A4 B4" on
      serial + screen + shell returns => COOPERATIVE THREADS VERIFIED (build/schedtest.png)
- [x] changelog + architecture-map; version v2.49.0
- [x] refresh USB D:
- [ ] NEXT: S4b preemptive -- scheduler called from the timer ISR (swap iretq frame stack) in
      the post-EBS kgo world (timer-driven involuntary context switch)
