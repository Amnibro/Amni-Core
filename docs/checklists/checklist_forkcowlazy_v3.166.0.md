# Checklist — v3.166.0: two-CR3 parent/child COW isolation (fork-isolation essence)

- [x] Scan: all mechanisms proven; full cow2-fork+#PF interleave is intricate + crown-jewel-risky -> ALT (C) two-CR3 isolation proof (parent=firmware CR3, child=built set) is the safe honest rung
- [x] Guardian council (docs/guardian_councils/guardian_council_forkcowlazy_v3.166.md) — unanimous, isolation proof without touching the fork machinery
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.166.bak BEFORE editing (DONE)
- [x] ksubstrate.c: amni_sub_forkcowlazy_probe — shared page orig (g_pf_pool frame0) init to V0; build CHILD set (identity i<16 RW except cva 0x40000000 -> orig RO P|PS); mode 1 COW (copy_base=2); install test IDT (#PF gate) via lidt + save/restore; save firmware CR3 (PARENT) + CR0; CR0.WP; switch to CHILD cr3; WRITE Vc to cva -> #PF -> COW -> child PTE -> copy; read back cread; switch BACK to PARENT (firmware) cr3 + restore IDT/CR0; read orig (pread); VERIFY trap_count==1 + vec==14 + handled==1 + cread==Vc (child saw its write) + pread==V0 (PARENT shared page UNCHANGED) + copy got Vc + copy preserved pat + orig still V0
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_forkcowlazy_probe; gated ioctl 0x41570019 -> result@0, trap_vec@4, nhandled@8
- [x] forkcowlazy.c (ioctl 0x41570019; ok = r==1 && tv==14 && nh==1; marker via fd 2) + build.sh + build_all.sh staging
- [x] qforkcowlazy.ps1 (serial, port 55858; launches `linux /forkcowlazy`, self-contained)
- [x] Build clean: build_all.sh (BOOTX64.EFI 781824 bytes; EXIT=0 -- a grep|head SIGPIPE had spuriously shown K=1) + fetch_node.sh
- [x] VERIFIED `linux /forkcowlazy`: `forkcowlazy-17 child-cow-isolated-parent-page-unchanged n=1 vec=14 r=1` + exit 0 (child wrote a shared RO page -> private COW copy; parent's shared page UNCHANGED = true fork isolation via lazy COW). "AMNI_COWFORK armed" line = harmless name-heuristic on "forkcow", probe is gated/ioctl-driven
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qforkcow (cow2 fork path byte-unchanged) + qlivecow2 livecow2-17 + qcowfaultn cowfaultn-17; (qreg covers qnode/all probes)
- [x] full qreg suite 5399/0 ALL GREEN; node thello all-four True (qreg `node --version v22` False = known cold-compile flake, confirmed via standalone qnode node-version-printed=True). (Did NOT rebuild the ESP during this qreg.)
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (fork isolation proven) updated
- [x] VERSION bump 3.165.0 -> 3.166.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = two-CR3 parent/child COW isolation [child COWs, parent unchanged]; a SCHEDULED cow2 child under the live handler is the remaining lifecycle integration) + pushed origin/master
- [x] memory file updated
