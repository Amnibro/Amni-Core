# Checklist — v3.143.0: scale cow2 past 2 children (up to 4 concurrent)

- [x] Scan: v3.142 reaper is N-ready but page-table pool bound to 2 (g_win3/g_win4 the only spare sets; cow2 mem pool 0xA00000 fits exactly 2); amni_sub_fork2_cr3n selects g_win3(0)/g_win4(1); g_win3/g_win4 ALSO used by level-1 cow + coro + diagnostic forks (must NOT disturb)
- [x] Guardian council (docs/guardian_councils/guardian_council_cow2_scale_v3.143.md) — unanimous, dedicated cow2 array for idx>=2, idx 0/1 byte-identical
- [x] Back up ksubstrate.c + linuxabi.c + efi_main.c -> backups/<f>.v3.143.bak BEFORE editing
- [x] ksubstrate.c: NEW cow2pt_t g_cow2x[2] (struct pml4/pdpt/pd, aligned 4096); amni_sub_fork2_cr3n now bounds idx (idx<0||idx>=4 -> return 0) and selects g_win3(idx0)/g_win4(idx1)/g_cow2x[idx-2](idx2,3) — children 0/1 take the IDENTICAL path as before
- [x] linuxabi.c: case 57 cow2 bound g_lx_cow2_n<2 -> <4 (one literal)
- [x] efi_main.c: cow2 pool efi_alloc 0xA00000 -> 0x1200000 (fits 4x[prog|stack]+slack) + banner "up to 4 children"
- [x] wmcc3.c (present 3 consoles A/B/C, move B/C to distinct rows; fork 3 cow2 children each streaming 3 lines via its own pipe across yields; parent drains all 3 + AMNI_WM_WRITE into each window; bandrows rA/rB/rC; wait4 all 3 -> w1==pid1 w2==pid2 w3==pid3 + exit codes 3/4/5) + build.sh recipe + build_all.sh staging
- [x] qwmcc3.ps1 (serial, port 55752) + qwmcc3_shot.ps1 (screendump, ports 55754/55756)
- [x] Build clean: build_efi.sh (BOOTX64.EFI 764928 bytes — BSS growth no file-size change) + build_all.sh (staged wmcc3) + fetch_node.sh
- [x] VERIFIED `linux cow2:/wmcc3`: THREE children, THREE isolated cr3 (7da9a000 pid2, 7da9b000 pid3, 7da9c000 pid4), all streamed 3 rows each, ALL THREE reaped -> `wmcc3-17 three-children-all-reaped e1=3 e2=4 e3=5 rA=3 rB=3 rC=3` + exit 0
- [x] SCREENSHOT delivered: three windows streaming (A/B/C, each 3 rows)
- [x] NO regression (kernel change so verified broadly): qwmcc wmcc-17 + qwmcc2 wmcc2-17 (2-child paths byte-identical), qforkcow3b, qforkcow3exec, qforkcow3win, qforkcow, qnode True/True, qclaudecli 2.1.112, qwmstream, qwmtwo
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.142.0 -> 3.143.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest limitation = bound is now 4 static sets, not truly dynamic-N) + pushed origin/master
- [x] memory file updated (cow2 scales to 4 children)
