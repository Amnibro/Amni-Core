# Checklist — v3.45.0 paging-window primitive

- [x] Backups → `backups/{ksubstrate.c,ksubstrate.h,efi_main.c}.v3.45.0.bak`
- [x] Investigated substrate paging: amni_sub_pte / amni_sub_paging_probe (S1 — switches to our CR3 + back, proven) / g_sub_pml4,pdpt,pd[16][512] (identity 16GiB 2MiB or 512GiB 1GiB)
- [x] `amni_sub_map_window_probe(vaddr,phys)` (ksubstrate.c): identity 16GiB 2MiB-pages EXCEPT one 2MiB window vaddr→phys; switch CR3; alias test both ways (write@vaddr/read@phys, write@phys/read@vaddr); restore firmware CR3. 2MiB-align guard + first-16GiB range guard.
- [x] `pgwin` command (efi_main.c, gated/manual — NOT in autorun) + `scripts/qpgwin.ps1`
- [x] VERIFIED in-VM: `pgwin` → phys 0x7BE00000, vaddr 0x100000000 → **PAGING-WINDOW PRIMITIVE VERIFIED**, firmware CR3 restored, boot services intact
- [x] run_tests ALL GREEN (test_linuxabi untouched)
- [x] boot_smoke PASS (pgwin manual → unaffected) + flagship OK + pgwin re-confirmed (pgwin-verified=True)
- [x] changelog + node_plan + arch-map + memory + USB (699392 B) + commit/push
- Next (v3.47.0): full native loader — lx_map_range(vaddr,size) maps the binary's whole linked range (0x200000→~0xE8A0000) to a fresh contiguous block; load segments at their vaddrs + interp + stack; run the native ET_EXEC under the window CR3 (one-way switch like amni_linux_run, restore on exit) → native claude --version (Bun output works natively).
