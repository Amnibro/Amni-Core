# Checklist — v3.170.0: verify fk_cr3 covers the COW handler + BSS (cowgate prerequisite)

- [x] Scan + read cow_build2 (ksubstrate.c line 884): the cow2 child CR3 IDENTITY-maps the first 16 GiB RW (tgt=v) except the 2 COW windows -> the COW BSS/handler (low kernel phys < 2 GiB) ARE covered RW. Confirm host-side.
- [x] Guardian council (docs/guardian_councils/guardian_council_fkcov_v3.170.md) — unanimous, read-only walk into the substrate set, no cow2 side effects
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.170.bak BEFORE editing; linuxabi.c (crown jewel) NOT edited (DONE)
- [x] ksubstrate.c: amni_sub_fkcov_probe — cow_build2(g_sub_pml4/pdpt/pd, 0x40000000, pbase, 0x60000000, pbase+2MiB) builds a cow2-IDENTICAL CR3 into the SUBSTRATE set (NOT cow2's g_win3/g_win4/g_cow2pool -> no cow2 state touched); read-only WALK (PML4->PDPT->PD->PT, honoring 1GiB/2MiB leaves) for the 3 targets (g_pf_pool, g_split_pt, &amni_sub_isr_pf); count present + RW; return 1 iff present==3 && rw==3
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_fkcov_probe; gated ioctl 0x4157001D -> result@0, mapped@4, rwc@8
- [x] fkcov.c (ioctl 0x4157001D; ok = r==1 && mp==3 && rw==3; marker via fd 2) + build.sh + build_all.sh staging
- [x] qfkcov.ps1 (serial, port 55866; launches `linux /fkcov`, self-contained)
- [x] Build clean: build_all.sh (BOOTX64.EFI 789504 bytes; EXIT=0) + fetch_node.sh (rebuilt BEFORE launching qreg)
- [x] VERIFIED `linux /fkcov`: `fkcov-17 cow2-child-cr3-maps-COW-handler+BSS mapped=3 rw=3 r=1` + exit 0 (the cow2 child CR3 maps the #PF handler + g_pf_pool + g_split_pt present+RW -> a scheduled cow2 child faulting under fk_cr3 reaches the handler+data, no triple-fault from missing mappings = the cowgate prerequisite is VERIFIED)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe, READ-ONLY walk)
- [x] NO regression (KERNEL change, GATED, READ-ONLY, NO crown-jewel edit): qforkcow4k forkcow4k-17 + qcowfaultn cowfaultn-17 + qforkcow (cow2 byte-unchanged); (qreg covers qnode/all probes)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, clean -- ESP untouched during qreg)
- [x] CHANGELOG + node_plan + arch-map + cowgate_scheduled_fork_design.md (prerequisite VERIFIED) updated
- [x] VERSION bump 3.169.0 -> 3.170.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = host-verified that fk_cr3 maps the COW handler+BSS -> the cowgate prerequisite is resolved; the careful crown-jewel insertion [mark a page RO in fk_cr3 + case 57/60/61] remains) + pushed origin/master
- [x] memory file updated
