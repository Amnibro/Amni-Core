# Checklist — v3.113.0: concurrent fork SCALES to two children (multi-process model generalizes)

- [x] Scan: v3.112 single-child machinery; identify single-child assumptions
- [x] Found: (1) case-57 cow2 gate `!g_lx_cow2_live` blocks 2nd fork; (2) amni_sub_fork2_cr3 always uses g_win3 -> 2nd child overwrites 1st child's page tables
- [x] Guardian council (docs/guardian_councils/guardian_council_concurrent_fork_v3.113.md)
- [x] Back up revert targets (backups/{linuxabi.c,efi_main.c}.v3.113.bak)
- [x] ksubstrate.c: amni_sub_fork2_cr3n(idx,...) selects g_win3 (0) / g_win4 (1); amni_sub_fork2_cr3 wraps idx 0 + ksubstrate.h decl
- [x] linuxabi.c: g_lx_cow2_n per-fork counter; case-57 per-child pool window (prog=base+n*0x400000, stack=base+0x200000+n*0x400000) + amni_sub_fork2_cr3n(cidx,...); gate g_lx_cow2_n<2; reset on run-start + set_cowfork2
- [x] efi_main.c: cow2 pool alloc 0x600000 -> 0xA00000 (2x[prog|stack])
- [x] forkcow3b.c (parent forks 2 children A/B [status 5,6], g_pg+=100, wait4(-1) x2) + build.sh recipe + build_all.sh staging + qforkcow3b.ps1 (port 55643)
- [x] Build clean; forkcow3b staged (5424 bytes)
- [x] VERIFIED `linux cow2:/forkcow3b`: two distinct [F2reg cr3=7dacf000(g_win3) + 7dad0000(g_win4)] -> forkcow3b-2kids-17 both-concurrent-isolated + exit 0 (both reaped pids 2,3; statuses 5+6=11; parent g_pg=1100 isolated)
- [x] NO regression: 1-child concurrent fork (qforkcow3) still True; node True/True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.112.0 -> 3.113.0
- [x] commit (NO coauthor trailer) + push origin/master
- HONEST BOUND: 2 children = the 2 spare substrate page-table sets (g_win3/g_win4); N>2 needs dynamic page-table allocation (next rung)
