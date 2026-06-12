# Checklist — v3.167.0: multi-page SELECTIVE fork COW isolation (realistic fork shape)

- [x] Scan: full scheduled cow2+#PF (A) needs per-slice live-IDT gating inside lx_run_one/lx_park (crown jewel) -> too invasive to gate cleanly; ALT (B) multi-page selective fork isolation is the strong safe rung (v3.159 selectivity + v3.166 isolation)
- [x] Guardian council (docs/guardian_councils/guardian_council_forkcowlazyn_v3.167.md) — unanimous, selective isolation without scheduler surgery; (A) deferred with precise blocker
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.167.bak BEFORE editing (DONE)
- [x] ksubstrate.c: amni_sub_forkcowlazyn_probe — 4 shared pages (g_pf_pool frames 0-3, each init v0[k]); build CHILD set (cva[k] 0x40000000+k*2MiB -> orig[k] RO P|PS; identity else RW); mode 1 COW copy_base=4; test IDT (#PF gate); save firmware CR3 (PARENT) + CR0; CR0.WP; switch to CHILD cr3; loop: write pages 0,2 (vc[k]) + read all 4 (cr[k]); switch BACK to PARENT cr3 + restore IDT/CR0; read parent orig[k] (pr[k]); VERIFY trap_count==2 + vec==14 + handled==2 + next==2 + ALL pr[k]==v0[k] (parent unchanged) + per WRITTEN page: cr==vc & child-PTE off parent & copy holds vc + per UNWRITTEN page: cr==v0 (shared read-through) & child-PTE==parent phys (shared)
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_forkcowlazyn_probe; gated ioctl 0x4157001A -> result@0, trap_vec@4, nhandled@8
- [x] forkcowlazyn.c (ioctl 0x4157001A; ok = r==1 && tv==14 && nh==2; marker via fd 2) + build.sh + build_all.sh staging
- [x] qforkcowlazyn.ps1 (serial, port 55860; launches `linux /forkcowlazyn`, self-contained)
- [x] Build clean: build_all.sh (BOOTX64.EFI 784384 bytes; EXIT=0) + fetch_node.sh (rebuilt BEFORE launching qreg)
- [x] VERIFIED `linux /forkcowlazyn`: `forkcowlazyn-17 selective-fork-cow-2of4 child-private parent-all-unchanged n=2 vec=14 r=1` + exit 0 (child wrote 2of4 shared pages -> private copies, read 2 -> shared, parent's 4 pages ALL unchanged = selective lazy COW fork isolation). "AMNI_COWFORK armed" = harmless name-heuristic on "forkcow", probe is gated
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qforkcow (cow2 fork path byte-unchanged) + qforkcowlazy forkcowlazy-17 + qcowfaultn cowfaultn-17; (qreg covers qnode/all probes)
- [x] suite 5399/0 ALL GREEN; single-probes all True (qforkcow/qforkcowlazy/qforkcowlazyn/qcowfaultn + standalone qnode True/True). 1st qreg run = the KNOWN serial-flood/wedge flake (early probes True [exectest/selfexe/busybox echo], then a GUI/input probe wedged the serial -> spurious broad-False); confirmed NOT a regression via single-probes + standalone qnode; re-ran qreg for a clean record
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (multi-page selective fork isolation) updated
- [x] VERSION bump 3.166.0 -> 3.167.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = multi-page selective fork COW isolation [copy only written pages, share rest, parent unchanged]; the SCHEDULED cow2 child [per-slice live-IDT gating in the scheduler] is the deferred deep integration) + pushed origin/master
- [x] memory file updated
