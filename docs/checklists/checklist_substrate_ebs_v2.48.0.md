# Checklist — Substrate S3: survive ExitBootServices v2.48.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.48.0.bak
- [x] ksubstrate.c: amni_sub_pack_pixel(r,g,b,bgr) pure (BGRX {b,g,r,a}); amni_sub_prepare
      (build_gdt + build_our_idt(0x08) + build_paging, no load); amni_sub_takeover_install
      (lgdt ours+far-ret CS 0x08+DS/ES/SS 0x10, lidt ours, load CR3 ours, pic_remap+pit 1000Hz
      +unmask IRQ0; NO sti); amni_sub_tick() -> g_sub_tick
- [x] ksubstrate.h: decls
- [x] efi_main.c: raw fb draw helpers (kgo_px/fill/text via FONT8X8 + amni_sub_pack_pixel,
      kgo_u2d); `kgo`/`takeover`: capture gG fb; prepare; cli; get_memory_map(static buf)+
      exit_boot_services(gImageHandle,key) retry; FAIL->report+sti+return; SUCCESS->
      takeover_install+sti+raw-serial+draw banner+infinite spin redraw tick counter+serial
- [x] test_ksubstrate.c: amni_sub_pack_pixel test (BGRX 0xFF123456, RGBX 0xFF563412)
- [x] host-verify test_ksubstrate (18/18)
- [x] build_all OK (BOOTX64.EFI 550912 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal path unchanged -- kgo never auto-run)
- [x] VERIFIED LIVE: qshot_serial `kgo` -> exit_boot_services SUCCESS, POST-EBS framebuffer
      "AMNI-CORE OWNS THE MACHINE" + timer ticks 500..2000 (raw COM1) + tick counter 2630 on
      screen (build/kgo.png). Amni-Core owns the machine with NO firmware.
- [x] changelog + architecture-map; version v2.48.0
- [x] refresh USB D:
- [ ] NEXT: S4 threads + scheduler (context switch on timer tick, 2-3 threads interleave proof)
