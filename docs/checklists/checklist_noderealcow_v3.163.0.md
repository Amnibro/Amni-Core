# Checklist — v3.163.0: wire sourcing -> builder (a child set from node's REAL extents under the #PF-COW handler)

- [x] Scan: both halves proven (COW policy v3.157-160 + sourcing v3.161-162); WIRE them = build a child set from g_bm_*/g_mm_* + run under #PF-COW
- [x] Guardian council (docs/guardian_councils/guardian_council_noderealcow_v3.163.md) — unanimous, real-image RO-share + pool-backed COW heap, honest split
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.163.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: amni_efi_get_sourced(ib,isz,stk,mlo,mhi) getter exposing g_bm_*/g_mm_*
- [x] ksubstrate.c: amni_sub_noderealcow_probe — read sourced extents (return -3 if g_bm_img_base==0); kref=*(img_base) direct kernel read; build child set: IMAGE window (VA 0x40000000) -> node's REAL base_al (2MiB-aligned img_base) RO+PS (shared), 2 HEAP windows (VA 0x80000000+k*2MiB) -> pool frames RO+PS (RO->COW); g_pf_mode=1/copy_base=2; install #PF gate; CR0.WP; CR3-switch; child READS image at +off (ciref) + WRITES 2 heap pages; restore; VERIFY trap_count==2 + vec==14 + handled==2 + next==2 + ciref==kref (child read node's REAL image bytes, shared) + image PTE still==base_al (0 copies) + per heap page: written->private copy & parent unchanged
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_noderealcow_probe; gated ioctl 0x41570016 -> result@0, trap_vec@4, nhandled@8
- [x] noderealcow.c (open /dev/fb0; ioctl 0x41570016; ok = r==1 && tv==14 && nh==2; marker via fd 2, prints r [incl negative for diag]) + build.sh + build_all.sh staging
- [x] qnoderealcow.ps1 (serial, port 55852; runs `linux /usr/bin/node /thello.js` [95s drain] THEN `linux /noderealcow`)
- [x] Build clean: build_all.sh (BOOTX64.EFI 777216 bytes) + fetch_node.sh
- [x] VERIFIED `linux /noderealcow` after node: `noderealcow-17 child-shares-node-real-image+cows-heap n=2 vec=14 r=1` + exit 0 (child SHARES node's REAL image [reads its actual bytes, 0 faults] + COWs heap on write)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qnoderegions noderegions-17 + qcowfaultn cowfaultn-17 (builder template intact); (qreg covers qnode/qnoderealmap/qnodecow/qcowfault/qforkcow3/qwmkbsh/qclaudecli)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (sourcing->builder wired) updated
- [x] VERSION bump 3.162.0 -> 3.163.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = child set built from node's REAL extents: image=node's real phys RO-shared [reads node's bytes], heap=pool-backed COW driven by node's real numbers; a LIVE forked node child under the handler is the remaining integration) + pushed origin/master
- [x] memory file updated
