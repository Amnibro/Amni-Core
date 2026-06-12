# Checklist — v3.158.0: a frame allocator + multi-page COW (the #PF handler copies any page)

- [x] Scan: v3.157 = single #PF-COW page w/ one pre-reserved copy; extend to a FRAME ALLOCATOR so the handler copies ARBITRARY faulting pages on demand (node-fork-grade); design doc step 4
- [x] Guardian council (docs/guardian_councils/guardian_council_cowfaultn_v3.158.md) — unanimous, mode-gated shared handler, v3.157 untouched
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/<f>.v3.158.bak BEFORE editing
- [x] ksubstrate.c: g_pf_pool[16MiB] + g_pf_mode/g_pf_pool_base/g_pf_next globals; amni_sub_pf_dispatch gains a mode-1 branch (CR2 -> wi/wj -> &g_sub_pd[wi][wj]; extract orig phys; np = pool_base+(3+next)*2MiB; copy orig->np; repoint RW|P|PS; invlpg); v3.157 amni_sub_cowfault_probe sets g_pf_mode=0 explicitly (mode-0 path byte-identical)
- [x] ksubstrate.c: amni_sub_cowfaultn_probe (3 RO windows at 1/2/3 GiB over a 2MiB-aligned 16MiB pool [originals frames 0-2, copies bump-alloc from frame 3]; install IDT w/ #PF gate; CR0.WP; CR3-switch; write 3 sentinels; restore; verify trap_count==3 + vec==14 + handled==3 + next==3 + per-page: copy got sentinel + copy preserved pattern + ORIGINAL unchanged)
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_cowfaultn_probe; gated ioctl 0x41570012 -> writes result@0, trap_vec@4, nhandled@8
- [x] cowfaultn.c (open /dev/fb0; ioctl 0x41570012; ok = r==1 && tv==14 && nh==3; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qcowfaultn.ps1 (serial, port 55844; launches `linux /cowfaultn`)
- [x] Build clean: build_efi.sh (BOOTX64.EFI 769536 bytes) + build_all.sh + fetch_node.sh
- [x] VERIFIED `linux /cowfaultn`: 3 distinct RO pages each faulted, the handler allocated a fresh frame per fault + copied + repointed -> `cowfaultn-17 frame-alloc-cow-3-pages n=3 vec=14 r=1` + exit 0 (3 faults, 3 frames, each copy got its sentinel + preserved its pattern, each original UNCHANGED = 3 independent COW isolations from a live allocator)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verified broad): qcowfault cowfault-17 (v3.157 mode-0 still passes), qnode True/True, qforkcow3, qwmkbsh wmkbsh-17, qclaudecli 2.1.112
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (step 4 DONE) updated
- [x] VERSION bump 3.157.0 -> 3.158.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = allocator-backed multi-page COW proven in a gated probe; node-fork integration [per-region marking + run the child under this handler] is the final step) + pushed origin/master
- [x] memory file updated
