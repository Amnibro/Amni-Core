# Checklist — v3.169.0: cowgate scheduled-fork DESIGN + 4KiB-granular fork COW isolation

- [x] Scan + ANALYSIS-FIRST: read lx_run_one/lx_park/case 57/60/61 (linuxabi.c) -> the scheduled cowgate needs fk_cr3 to map the COW BSS + a target page RO in fk_cr3 + CR0.WP/vec14 -> ALL crown-jewel edits -> per the prompt, ship the DESIGN DOC + a safe win, do NOT edit the scheduler speculatively
- [x] docs/design/cowgate_scheduled_fork_design.md — the full lx_run_one/lx_park resume/park analysis, the install-vec14-once simplification (only the child has a RO page), the fk_cr3-must-map-the-handler-BSS requirement, the eager-vs-lazy tension, the precise risk -> insertion DEFERRED to a careful dedicated effort
- [x] Guardian council (docs/guardian_councils/guardian_council_forkcow4k_v3.169.md) — unanimous, design + 4KiB safe win, NO scheduler edit
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.169.bak BEFORE editing; linuxabi.c (crown jewel) NOT edited (DONE)
- [x] ksubstrate.c: amni_sub_forkcow4k_probe — split a 2MiB region into 4KiB PTEs (g_split_pt maps VA 0x40000000's 2MiB to pool block blk; g_sub_pd[1][0] -> g_split_pt); mark the target 4KiB page (idx 16, VA cva) RO -> orig4k; g_pf_mode=2, g_pf_live_pte=&g_split_pt[idx], g_pf_live_copy=copy4k; test IDT (#PF gate); save firmware CR3 (PARENT) + CR0; CR0.WP; switch to CHILD; WRITE cva (4KiB page) -> #PF -> mode-2 4KiB COW; read back cread; switch BACK to PARENT + restore IDT/CR0; read orig4k (pread); VERIFY trap_count==1 + vec==14 + handled==1 + cread==Vc + pread==V0 (parent 4KiB UNCHANGED) + copy4k==Vc + copy preserved pat + leaf repointed off orig4k + orig4k==V0
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_forkcow4k_probe; gated ioctl 0x4157001C -> result@0, trap_vec@4, nhandled@8
- [x] forkcow4k.c (ioctl 0x4157001C; ok = r==1 && tv==14 && nh==1; marker via fd 2) + build.sh + build_all.sh staging
- [x] qforkcow4k.ps1 (serial, port 55864; launches `linux /forkcow4k`, self-contained)
- [x] Build clean: build_all.sh (BOOTX64.EFI 787968 bytes; EXIT=0) + fetch_node.sh (rebuilt BEFORE launching qreg)
- [x] VERIFIED `linux /forkcow4k`: `forkcow4k-17 4KiB-granular-fork-cow child-private parent-page-unchanged n=1 vec=14 r=1` + exit 0 (split 2MiB->4KiB, one 4KiB page RO, child writes -> 4KiB private COW copy, parent's 4KiB page UNCHANGED = 4KiB-granular fork isolation matching real node pages)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED, NO crown-jewel edit; verify broad): qlivecow2 livecow2-17 (mode2 intact) + qforkcowlazyn forkcowlazyn-17 + qforkcow (cow2 fork byte-unchanged); (qreg covers qnode/all probes)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, fully clean -- ESP untouched during qreg)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.168.0 -> 3.169.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = cowgate scheduled-fork DESIGN DOC [analysis + deferred crown-jewel insertion] + 4KiB-granular fork isolation; the scheduled insertion is deferred to a careful dedicated effort) + pushed origin/master
- [x] memory file updated
