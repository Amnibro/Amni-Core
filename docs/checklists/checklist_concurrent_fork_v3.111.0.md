# Checklist — v3.111.0: concurrent-fork dump diagnostic (cow2:) — dual-window child CR3 + start-inputs VERIFIED, bad-ret_rip hypothesis REFUTED

- [x] Scan node_plan.md + memory: forkcow3 #GP localization (child faults at first instr under child CR3, CR2=0)
- [x] Found the committed tree has NO cow2/dual-window-child/fork-pend wiring (v3.95 ref never committed; only forkcow3.c + qforkcow3.ps1 exist untracked)
- [x] Guardian council (docs/guardian_councils/guardian_council_concurrent_fork_v3.111.md)
- [x] Back up revert targets (backups/{linuxabi.c,efi_main.c,ksubstrate.c,linuxabi.h,ksubstrate.h}.v3.111.bak)
- [x] ksubstrate.c: amni_sub_fork2_cr3 (copy both 2MiB windows parent->child + cow_build2 g_win3 dual-window, return child CR3) + ksubstrate.h decl
- [x] linuxabi.c: g_lx_cow_stack_cp + amni_linux_set_cowfork2 + case-57 cow2 diagnostic branch (build dual CR3 + DUMP + one-shot fall-through to vfork) + linuxabi.h decl
- [x] efi_main.c: cow2: prefix parse (before cow:) + dual-window arm (efi_alloc 0x600000 -> prog_cp + stack_cp) + skip the forkcow substring auto-arm under cow2
- [x] forkcow3.c + qforkcow3.ps1 promoted to real artifacts: build.sh recipe (ET_EXEC @0x200000) + build_all.sh staging list
- [x] Build clean (no errors); forkcow3 staged (5376 bytes)
- [x] VERIFIED the dump (linux cow2:/forkcow3): rip=0x200007 (valid) rsp=0x7c20ff20 sin=1 (stack-in-window) wvb=0x200000 wph=0x7bc00000 ccr3=0x7dacf000 (dual CR3 built) pcpy=b8 39 00 00 00 0f 05 (mov eax,57;syscall = bit-exact program copy)
- [x] FINDING: every fork-start input is VALID -> bad-ret_rip CR2=0 hypothesis REFUTED; root cause = the START MECHANISM (old single-window dup_window left the stack UNMAPPED + clone-style start, not a bad address/copy). Program fell through to vfork, exit 1 (BAD expected for serial), NO crash.
- [x] NO regression: boot_smoke PASS; level-1 cow: forkcow True; node restaged
- [x] full qreg ALL-REG-PASS (first run hit a VCLICK_L input-flood wedge -> all-False; confirmed harness flood via single-probes node True/True + forkexec4 True/True + boot PASS + qforkcow True; clean re-run ALL-REG-PASS, serial 19664B)
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.110.0 -> 3.111.0
- [x] commit (NO coauthor trailer; INCLUDED forkcow3.c + qforkcow3.ps1) + push origin/master
