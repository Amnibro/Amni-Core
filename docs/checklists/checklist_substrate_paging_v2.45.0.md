# Checklist — Substrate S1: own paging (CR3) v2.45.0

- [x] Back up ksubstrate.c/.h, efi_main.c, test_ksubstrate.c -> backups/*.v2.45.0.bak
- [x] ksubstrate.c: g_sub_pml4/pdpt[512] + g_sub_pd[16][512] (4KiB-aligned BSS);
      amni_sub_pte(addr,flags) pure; cpuid_has_1gib (CPUID 0x80000001 EDX bit26);
      amni_sub_build_paging -> PML4[0]->PDPT; 1GiB: PDPT[i]=(i<<30)|P|RW|PS (0..512GiB) else
      2MiB: PDPT[0..15]->PD, PD[j]=(i<<30|j<<21)|P|RW|PS (0..16GiB);
      amni_sub_paging_probe -> save firmware CR3, cli, load ours, write+readback testvar +
      touch fb, restore firmware CR3, sti; return RW ok
- [x] ksubstrate.h: decl amni_sub_pte, amni_sub_paging_probe
- [x] efi_main.c: `substrate` command S1 stage with gG.fb; print CR3, 1GiB/2MiB, RW ok, fb,
      restored => PAGING OWNERSHIP VERIFIED
- [x] test_ksubstrate.c: amni_sub_pte test (addr mask + P|RW|PS)
- [x] host-verify test_ksubstrate (13/13)
- [x] build_all OK (BOOTX64.EFI 541184 bytes); run_tests green (5399 + ksubstrate); boot_smoke
      PASS (normal boot path unchanged)
- [x] VERIFIED LIVE: qshot_serial `substrate` -> 2MiB 0..16GiB, OUR CR3=0x3DA38000, RW=OK,
      fb=0x80000000, restored => PAGING OWNERSHIP VERIFIED (build/substrate_paging.png)
- [x] changelog + architecture-map; version v2.45.0
- [x] refresh USB D:
- [ ] NEXT: S2 timer (APIC/PIT firing our IDT handler, tick count serial-traced)
