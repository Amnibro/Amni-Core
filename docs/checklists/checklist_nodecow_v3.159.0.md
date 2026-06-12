# Checklist — v3.159.0: node-fork integration probe (lazy/selective #PF-COW over a contiguous multi-page parent region)

- [x] Scan: v3.158 = frame allocator copies any faulting page (all 3 written); node-fork needs SELECTIVITY (write→private copy, untouched→shared with parent); design doc step 5
- [x] Guardian council (docs/guardian_councils/guardian_council_nodecow_v3.159.md) — unanimous, selective multi-page probe, dispatch result-preserved
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/<f>.v3.159.bak BEFORE editing
- [x] ksubstrate.c: add g_pf_copy_base global (init 3); mode-1 dispatch np = pool_base+(g_pf_copy_base+next)*2MiB; cowfaultn_probe sets g_pf_copy_base=3 (byte-result-identical)
- [x] ksubstrate.c: amni_sub_nodecow_probe — 4 contiguous RO windows (va 0x40000000+k*2MiB) over the 16MiB pool [origs frames 0-3, copies from frame 4]; fill each orig[k][0]&[8]=pv[k]; build page tables (windows RO P|PS, else identity P|RW|PS); g_pf_mode=1/pool_base/next=0/copy_base=4; install IDT #PF gate; CR0.WP; CR3-switch; write pages 0,2 (read back) + read pages 1,3; restore; VERIFY trap_count==2 + vec==14 + handled==2 + next==2 + per page: written→child saw write & copy holds sentinel & copy preserved pv & PTE repointed off parent & PARENT UNCHANGED; untouched→child read==pv (read-through) & PTE STILL==parent phys (shared) & PARENT UNCHANGED
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_nodecow_probe; gated ioctl 0x41570013 -> result@0, trap_vec@4, nhandled@8
- [x] nodecow.c (open /dev/fb0; ioctl 0x41570013; ok = r==1 && tv==14 && nh==2; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qnodecow.ps1 (serial, port 55846; launches `linux /nodecow`)
- [x] Build clean: build_all.sh (BOOTX64.EFI 771584 bytes, nodecow staged) + fetch_node.sh
- [x] VERIFIED `linux /nodecow`: marker `nodecow-17 lazy-cow-2of4-pages n=2 vec=14 r=1` + exit 0 (2 written pages private + 2 untouched pages shared = selective COW; only 2 of 4 faulted = on-demand not eager)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qcowfaultn cowfaultn-17 (mode-1 still passes) + qcowfault cowfault-17 (mode-0) BOTH True; (qreg covers qnode/qforkcow3/qwmkbsh/qclaudecli)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (step 5 in-progress: selective COW proven) updated
- [x] VERSION bump 3.158.0 -> 3.159.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = selective lazy COW proven [write→private, untouched→shared]; running a REAL node child under the handler is the remaining integration) + pushed origin/master
- [x] memory file updated
