# Checklist — v3.164.0: #PF-COW through the LIVE guest IDT (live-execution bridge)

- [x] Scan: prior COW proofs use a throwaway IDT (lidt to g_sub_idt); a fork faults on the LIVE IDT -> patch ONLY vec14 in-place on the running guest's IDT + drive COW from a real loop
- [x] Guardian council (docs/guardian_councils/guardian_council_livecow_v3.164.md) — unanimous, gated containment makes the live-IDT attempt safe to try
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.164.bak BEFORE editing (DONE)
- [x] ksubstrate.c: amni_sub_livecow_probe — 4 RO windows over g_pf_pool (copy_base=4); sidt to read the LIVE IDT base; cli; SAVE the 16-byte vec14 descriptor (old14) + amni_sub_make_idt_gate(e14, amni_sub_isr_pf) IN-PLACE (no lidt); CR0.WP; CR3-switch; FOR-LOOP writes 4 RO pages (each faults -> COW via the LIVE IDT vec14) + kdone++; restore CR3/CR0; RESTORE old14 to the live IDT; sti; VERIFY trap_count==4 + vec==14 + handled==4 + next==4 + kdone==4 + per page COW'd (copy got sentinel + preserved pat + original unchanged)
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_livecow_probe; gated ioctl 0x41570017 -> result@0, trap_vec@4, nhandled@8
- [x] livecow.c (open /dev/fb0; ioctl 0x41570017; ok = r==1 && tv==14 && nh==4; marker via fd 2 + `alive=17` printed AFTER the ioctl returns = proof the live guest survived) + build.sh + build_all.sh staging
- [x] qlivecow.ps1 (serial, port 55854; launches `linux /livecow`, self-contained no node prerun)
- [x] Build clean: build_all.sh (BOOTX64.EFI 779264 bytes) + fetch_node.sh
- [x] VERIFIED `linux /livecow`: `livecow-17 loop-cow-via-LIVE-guest-idt n=4 vec=14 r=1 alive=17` + exit 0 (4 loop-driven COW faults routed through the LIVE guest IDT, all pages COW'd, IDT restored, guest kept executing + clean exit -- NO triple-fault)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qcowfaultn cowfaultn-17 + qnodecow nodecow-17 + qcowfault cowfault-17 (all intact); (qreg covers qnode/qnoderegions/qnoderealmap/qnoderealcow/qforkcow3/qwmkbsh/qclaudecli)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (live-IDT bridge) updated
- [x] VERSION bump 3.163.0 -> 3.164.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = #PF-COW routes through the LIVE guest IDT under real loop control flow + guest survives; RO pages still in a test CR3 [marking the guest's OWN pages RO = firmware page-table surgery, the remaining step]) + pushed origin/master
- [x] memory file updated
