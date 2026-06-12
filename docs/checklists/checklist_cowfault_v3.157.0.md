# Checklist — v3.157.0: a working #PF-driven copy-on-write page (Electron-unlock primitive)

- [x] Scan: execute the node-COW-fork design's FIRST gated probe (#PF gate -> COW-fault); templates = the PROVEN amni_sub_idt_probe (IDT install/restore) + amni_sub_map_window_probe (page tables + CR3 switch + fault-test)
- [x] Guardian council (docs/guardian_councils/guardian_council_cowfault_v3.157.md) — unanimous, gated probe on the proven templates
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/<f>.v3.157.bak BEFORE editing
- [x] ksubstrate.c: amni_sub_isr_pf (vector-14 ISR stub; `add $8,%rsp` pops the CPU error code before iretq) + amni_sub_pf_dispatch (read CR2, repoint leaf PD entry to the fresh copy frame RW|P|PS, invlpg, handled++) + amni_sub_cowfault_probe (build identity map with the test 2MiB page RO, pre-copy pp->cp, install IDT with the #PF gate, set CR0.WP, save+switch CR3, write the RO vaddr -> #PF -> handled -> retry, restore CR3/IDT/CR0, verify 6 conditions); 2MiB pages aligned at runtime from a 6MiB BSS buffer (static 2MiB align > 8KiB compiler max -> error, fixed)
- [x] ksubstrate.h: declare amni_sub_cowfault_probe
- [x] efi_syscalls.c: extern decl + gated ioctl 0x41570011 -> amni_sub_cowfault_probe(&tv,&cr2); writes result@0, trap_vec@4, cr2@8; returns 1
- [x] cowfault.c (open /dev/fb0; ioctl 0x41570011; r=a[0], tv=a[4]; ok = r==1 && tv==14; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qcowfault.ps1 (serial, port 55842; launches `linux /cowfault` -- NOT cow2, no fork)
- [x] Build clean: build_efi.sh (BOOTX64.EFI 767488 bytes) + build_all.sh + fetch_node.sh
- [x] VERIFIED `linux /cowfault`: the gated #PF-COW probe ran -> `cowfault-17 pf-driven-copy-on-write-page vec=14` + exit 0 (vec=14 = a REAL page fault was caught; the 6 conditions passed: trap_vec==14, handled==1, retry write landed, copy got the write, copy preserved the original data, ORIGINAL page UNCHANGED = true COW isolation)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- a kernel probe; the prompt allows a clear serial-verified result for a kernel probe)
- [x] NO regression (KERNEL change, GATED to the ioctl; verified broad): qnode True/True, qforkcow3, qforkcow3exec, qwmkbsh wmkbsh-17, qclaudecli 2.1.112
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (mark step 3 DONE) updated
- [x] VERSION bump 3.156.0 -> 3.157.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = proves the COW-fault PRIMITIVE in a self-contained gated probe; node-fork integration [per-region marking + frame allocator] is the next step) + pushed origin/master
- [x] memory file updated
