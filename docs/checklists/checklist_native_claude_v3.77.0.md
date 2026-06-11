# Checklist — v3.77.0: COW/CR3 fork arc — the address-space-isolation PRIMITIVE

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.77.md)
- [x] Backups → backups/{ksubstrate.c,efi_main.c}.v3.77.0.bak
- [x] amni_sub_cow_probe(vaddr,pp,cp) in ksubstrate.c: build 2 windows (g_sub_*=parent vaddr→pp, g_win2_*=child vaddr→cp); under parent CR3 write A; copy pp→cp (firmware identity); under child CR3 verify reads A + write B; under parent CR3 read → still A; restore firmware CR3; return isolated?
- [x] Decl in include/amni_core/ksubstrate.h
- [x] efi_main.c gated `pgcow` shell cmd (efi_alloc 2× 2MiB-aligned phys, call probe, print result + pgcow-ok-17)
- [x] qcow.ps1 runner (send "pgcow", grep pgcow-ok-17)
- [x] VERIFY: pgcow-ok-17 (isolation: parent reads A after child wrote B to same vaddr)
- [x] SAFETY: gated cmd (NOT in autorun); firmware CR3 restored; NO program-path/fork-path change
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS, qrg recursive=True
- [x] HONEST: COW/CR3 isolation PRIMITIVE verified; fork(57) wiring (process table + CR3 scheduler + copy child image) scoped next
- [x] changelog + node_plan + arch-map + version 3.77
- [ ] commit + push + ScheduleWakeup ≈90s
