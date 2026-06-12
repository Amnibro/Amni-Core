# Checklist — v3.160.0: real-region node-fork COW probe (node-shaped layout under the #PF-COW handler)

- [x] Scan: v3.159 = selective COW on a uniform 4-page region; node's real AS = a LIST of heterogeneous regions (shareable code / RO→COW heap / preserved PROT_NONE guard); design doc step 5 completion
- [x] Guardian council (docs/guardian_councils/guardian_council_noderegions_v3.160.md) — unanimous, node-shaped region-list probe, pool enlarged, results preserved
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/<f>.v3.160.bak BEFORE editing
- [x] ksubstrate.c: enlarge g_pf_pool 0x1000000 -> 0x2000000 (32MiB; cowfaultn/nodecow pbase + frame indices unchanged)
- [x] ksubstrate.c: amni_sub_noderegions_probe — 5 CODE pages (RO+shareable, frames 0-4), 3 HEAP pages (RO→COW, frames 5-7), 1 GUARD page (not-present P=0, preserved); g_pf_copy_base=8 (copies frames 8,9); build page tables (code+heap RO P|PS, guard not-present, else identity P|RW|PS); install IDT #PF gate; CR0.WP; CR3-switch; READ all 5 code pages + WRITE heap pages 0,2 (read back) + READ heap page 1; restore; VERIFY trap_count==2 + vec==14 + handled==2 + next==2 + per code page: child read==cv (read-through) & PTE==cphys (shared, 0 copies) & parent unchanged + per heap written: child saw write & copy holds sentinel & copy preserved hv & PTE off parent & PARENT UNCHANGED + heap un-written: read==hv & PTE==hphys (shared) & parent unchanged + GUARD slot PTE preserved (==0, never faulted)
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_noderegions_probe; gated ioctl 0x41570014 -> result@0, trap_vec@4, nhandled@8
- [x] noderegions.c (open /dev/fb0; ioctl 0x41570014; ok = r==1 && tv==14 && nh==2; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qnoderegions.ps1 (serial, port 55848; launches `linux /noderegions`)
- [x] Build clean: build_all.sh (BOOTX64.EFI 775168 bytes, noderegions staged) + fetch_node.sh
- [x] VERIFIED `linux /noderegions`: marker `noderegions-17 node-layout-cow code=5shared heap=2cow guard=preserved n=2 vec=14 r=1` + exit 0 (only heap writes faulted; code+guard 0 copies)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verified broad): qnodecow nodecow-17 + qcowfaultn cowfaultn-17 + qcowfault cowfault-17 ALL True; (qreg covers qnode/qforkcow3/qwmkbsh/qclaudecli)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (step 5 region-policy proven) updated
- [x] VERSION bump 3.159.0 -> 3.160.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = per-region node-shaped COW policy proven [share code / COW heap / preserve guard]; sourcing node's REAL region list + running its actual fork child is the remaining integration) + pushed origin/master
- [x] memory file updated
