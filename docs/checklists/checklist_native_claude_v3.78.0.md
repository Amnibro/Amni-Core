# Checklist — v3.78.0: COW/CR3 fork arc — isolated EXECUTION (child RUNS its own copied address space)

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.78.md)
- [x] Backups → backups/{ksubstrate.c,efi_main.c}.v3.78.0.bak
- [x] ksubstrate.c: g_win3_* 3rd page-table set + amni_sub_fork_probe(vaddr,pp,cp): stub at pp+0 + G=1 at pp+0x100000; build parent CR3 (g_win2 vaddr→pp) + child CR3 (g_win3 vaddr→cp); under parent CR3 run stub (G 1→2, ret 2); copy pp→cp (firmware identity); under child CR3 run stub (G 2→3, ret 3); under parent CR3 re-read G (==2, isolated); restore firmware CR3; return parent==2&&child==3&&parentfinal==2?
- [x] Decl in include/amni_core/ksubstrate.h
- [x] efi_main.c gated `pgfork` shell cmd (efi_alloc 2× 2MiB-aligned phys, call probe, print parent/child G + pgfork-ok-17)
- [x] qpgfork.ps1 runner (send "pgfork", grep pgfork-ok-17)
- [x] VERIFY: pgfork-ok-17 (child ran its OWN copied program, parent's copy untouched)
- [x] SAFETY: gated cmd (NOT in autorun); firmware CR3 restored; cli around CR3 switches; NO program-path/fork-path change
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (+pgfork), qrg recursive=True
- [x] HONEST: isolated-EXECUTION PRIMITIVE verified; fork(57) wiring (process table + dup image + CR3 scheduler + wait4) scoped next
- [x] changelog + node_plan + arch-map + version 3.78
- [x] commit + push + ScheduleWakeup ≈90s
