# Checklist — Substrate S0b: own the IDT + catch a trap v2.44.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.44.0.bak
- [x] ksubstrate.c: g_sub_idt[4096]/newidtr/oldidtr/trap_count/trap_vec (file-scope);
      amni_sub_make_idt_gate (16-byte gate encode); module-level asm ISR stubs
      amni_sub_isr_bp (vec 3) + amni_sub_isr_def (default) -- save volatiles+rbx, 16-align,
      shadow space, call dispatch, iretq; amni_sub_isr_dispatch (bump count, record vec);
      amni_sub_idt_probe (build IDT all->def + vec3->bp, sidt save, cli, lidt ours, int3,
      lidt firmware, sti; return count==1 && vec==3)
- [x] ksubstrate.h: decl amni_sub_make_idt_gate, amni_sub_idt_probe
- [x] efi_main.c: extended `substrate` command -> runs IDT probe, prints vec/count + VERIFIED
- [x] test_ksubstrate.c: IDT gate encoding test (offset split, selector, type 0x8E, IST0, rsvd)
- [x] host-verify test_ksubstrate (GDT + IDT gate, 10/10)
- [x] build_all OK (BOOTX64.EFI 539648 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal boot path unchanged)
- [x] VERIFIED LIVE: qshot_serial `substrate` -> serial: GDT verified + INT3 caught by OUR
      ISR (handler hits=1, vector=3), IDT restored => IDT OWNERSHIP VERIFIED (build/substrate_idt.png)
- [x] changelog + architecture-map; version v2.44.0
- [x] refresh USB D:
- [ ] NEXT: S1 own paging (PML4 identity-map RAM+fb+kernel, load CR3 ours while in boot
      services, verify RW + still running)
