# Checklist — Substrate S2: timer through our IDT v2.47.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.47.0.bak
- [x] ksubstrate.c: g_sub_tick (volatile); outb/inb inline; amni_sub_pit_divisor(hz) pure;
      module-level asm amni_sub_isr_timer (save volatiles+rbx, align, call timer_dispatch ->
      g_sub_tick++, EOI out 0x20,$0x20, iretq); build_our_idt shared (all->def,3->bp,0x20->timer)
      used by idt_probe + timer_probe; pic_remap (ICW 0x20-0x2F) + pit_init (mode2);
      amni_sub_timer_probe (save masks, cli, lidt ours, remap, unmask IRQ0, pit 1000Hz, sti,
      spin pause until tick>=3 or cap, cli, mask all, lidt firmware, restore masks, sti)
- [x] ksubstrate.h: decl amni_sub_pit_divisor, amni_sub_timer_probe
- [x] efi_main.c: `substrate` S2 stage -> print ticks + TIMER VERIFIED
- [x] test_ksubstrate.c: amni_sub_pit_divisor tests (1000->1193, 100->11931, 0-guard)
- [x] host-verify test_ksubstrate (16/16)
- [x] build_all OK (BOOTX64.EFI 542208 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal boot path unchanged); shell stays responsive after `substrate` (prompt returns)
- [x] VERIFIED LIVE: qshot_serial `substrate` -> PIT+PIC armed, IRQ0->0x20, ticks=3, restored
      => TIMER VERIFIED (build/substrate_timer.png)
- [x] changelog + architecture-map; version v2.47.0 (skipped 2.46 -- has a 6)
- [x] refresh USB D:
- [ ] NEXT: S3 ExitBootServices survival behind a SEPARATE `kgo`/`takeover` command (one-way):
      capture GOP fb, install GDT/IDT/CR3/timer permanently, final mapkey, exit_boot_services,
      draw to fb + spin timer with NO firmware -> screenshot
