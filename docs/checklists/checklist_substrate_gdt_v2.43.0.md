# Checklist — Substrate S0a: own the GDT v2.43.0

- [x] Back up efi_main.c, build_efi.sh, run_tests.sh -> backups/*.v2.43.0.bak
- [x] efi_main.c: save image handle (gImageHandle = img in efi_main)
- [x] src/kernel/ksubstrate.c + include/amni_core/ksubstrate.h:
      amni_sub_build_gdt(gdt[24]) pure builder; amni_sub_gdt_probe(cs_before,cs_during) =
      build, sgdt save, cli, lgdt ours, far-ret to 0x08, capture CS, lgdt firmware, far-ret
      back, sti (file-scope NON-static globals for asm refs; only CS touched; reversible)
- [x] efi_main.c: `substrate`/`ktest` command -> amni_sub_gdt_probe, print firmware CS +
      our-GDT CS (0x08) + restored; VERIFIED if cs_during==0x08
- [x] build_efi.sh OBJS += kernel/ksubstrate
- [x] tests/test_ksubstrate.c: host-verify descriptor bytes (code 0x00AF9A000000FFFF w/ L
      bit, data 0x00CF92000000FFFF, null) ; wired into run_tests.sh
- [x] host-verify test_ksubstrate (5/5)
- [x] build_all OK (BOOTX64.EFI 538624 bytes); run_tests green (5399 + ksubstrate + groups);
      boot_smoke PASS (normal boot path unchanged)
- [x] VERIFIED LIVE: qshot_serial `substrate` -> serial: image handle 0x3E5BE918, firmware
      CS 0x38, ran on OUR GDT CS=0x8, restored => GDT OWNERSHIP VERIFIED (build/substrate.png)
- [x] changelog + architecture-map; version v2.43.0
- [x] refresh USB D:
- [ ] NEXT: S0b IDT + a CPU trap (INT3) caught by our own handler, in-VM serial proof
