# Checklist — v3.165.0: in-place COW on the LIVE CR3 (the final page-table surgery)

- [x] Scan: all COW so far uses a separate TEST CR3; the last gap = fault on a guest's OWN page on the LIVE CR3 -> walk live firmware tables, split 2MiB, mark RO, COW in place
- [x] Guardian council (docs/guardian_councils/guardian_council_livecow2_v3.165.md) — unanimous, gated containment + data-only target + full save/restore
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.165.bak BEFORE editing (DONE)
- [x] ksubstrate.c: globals g_pf_live_pte + g_pf_live_copy + g_split_pt[512] (4KiB-aligned); amni_sub_pf_dispatch mode 2 (copy faulting 4KiB page orig->g_pf_live_copy, repoint *g_pf_live_pte to the copy P|RW, invlpg)
- [x] ksubstrate.c: amni_sub_livecow2_probe — target a g_pf_pool DATA page (blk+0x10000); walk LIVE cr3 (mov cr3; PML4[(va>>39)]->PDPT[(va>>30)]->PD[(va>>21)]); report leaf level (1=1GiB pdpte.PS / 3=4KiB / 2=2MiB pde.PS); SPLIT the 2MiB into g_split_pt (512 4KiB, target RO via (base_flags|P)&~RW); cli; save+patch vec14 in the LIVE IDT; *pde=split (point to PT, clear PS) + invlpg; CR0.WP; WRITE target -> #PF vec14 on LIVE CR3 -> COW; read back; restore CR0; *pde=old_pde + invlpg (restore huge page); restore vec14; sti; VERIFY trap_count==1 + vec==14 + handled==1 + rb==sentinel + copy got write + copy preserved orig + ORIGINAL page unchanged
- [x] BUG FOUND+FIXED (first run vec=00 r=0 leaf=2 = walk OK but no fault): target PT entry kept base_flags' RW bit -> page wasn't RO. FIX: (base_flags|P)&~RW -> vec=14 r=1
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_livecow2_probe; gated ioctl 0x41570018 -> result@0, trap_vec@4, leaf_level@8
- [x] livecow2.c (ioctl 0x41570018; ok = r==1 && tv==14; marker reports leaf + r) + build.sh + build_all.sh staging
- [x] qlivecow2.ps1 (serial, port 55856; launches `linux /livecow2`, self-contained)
- [x] Build clean: build_all.sh (BOOTX64.EFI 780288 bytes) + fetch_node.sh
- [x] VERIFIED `linux /livecow2`: `livecow2-17 in-place-live-cr3-cow leaf=2 vec=14 r=1` + exit 0 (live-CR3 walk + 2MiB split + RO mark + #PF on the LIVE CR3 + in-place COW + clean restore, guest survived -- NO triple-fault)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qlivecow livecow-17 + qcowfaultn cowfaultn-17 + qcowfault cowfault-17 (dispatch modes 0/1 intact); (qreg covers qnode/qnoderegions/qnoderealmap/qnoderealcow/qnodecow/qforkcow3/qwmkbsh/qclaudecli)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (1st qreg run showed `node --version v22` False = cold-compile flake; confirmed via standalone qnode node-version-printed=True; re-ran qreg for a clean record)
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (in-place live-CR3 COW DONE) updated
- [x] VERSION bump 3.164.0 -> 3.165.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = in-place COW on the LIVE CR3 via real firmware page-table surgery [2MiB split]; ALL node-fork mechanisms now proven; running the actual forked child's CR3 under the handler = the remaining lifecycle integration) + pushed origin/master
- [x] memory file updated
