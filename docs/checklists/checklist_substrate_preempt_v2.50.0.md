# Checklist — Substrate S4b: preemptive scheduling v2.50.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.50.0.bak
- [x] ksubstrate.c: g_pt[4]/g_pcur/g_pn/g_ptick; g_pstack_b/c[16384] aligned 16;
      amni_sub_seed_preempt (15 zero regs + iret frame RIP/CS/RFLAGS 0x202/RSP run_top/SS);
      module-asm amni_sub_isr_timer_preempt (EOI; push 15 GP; rsp->rcx; and -16/sub 32; call
      amni_sub_preempt; mov rax->rsp; pop 15; iretq); amni_sub_preempt (save cur, round-robin,
      return next); amni_sub_start_preempt (re-point IDT[0x20]->preempt ISR, seed B/C 0x08/0x10)
- [x] ksubstrate.h: decls
- [x] efi_main.c: kgo_exit_firmware shared helper (kgo refactored to use it); g_kgo_fb globals;
      kgo2_thread_a/b/c (counter loop + periodic draw + serial); `kgo2`/`ksched` command:
      capture fb; exit firmware; takeover_install; start_preempt(b,c); sti; run thread A
- [x] test_ksubstrate.c: amni_sub_seed_preempt frame-layout test
- [x] host-verify test_ksubstrate (28/28)
- [x] build_all OK (BOOTX64.EFI 558592 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal path unchanged; kgo2 never auto-run)
- [x] VERIFIED LIVE: qshot_serial `kgo2` -> 3 threads A/B/C all advance with NO yields
      (serial B:64 A:64 C:64...; screen THREAD A/B/C ~450M each, fair-shared) build/kgo2.png
- [x] changelog + architecture-map; version v2.50.0
- [x] refresh USB D:
- [ ] NEXT: S5 GPU -- PCIe enum (efi_pci_io), map GPU BARs, real PM4 ring from pm4.c + doorbell,
      submit NOP/DISPATCH + read fence (QEMU std-vga != real AMD GPU -- note hardware gap)
