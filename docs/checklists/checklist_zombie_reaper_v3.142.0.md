# Checklist — v3.142.0: cow2 multi-zombie reaper (reap BOTH concurrent children)

- [x] Scan: v3.141 flagged cow2 wait4 tracks one zombie (g_lx_zpid) -> 2nd wait4 returns -10; root cause = single global slot overwritten by the 2nd exiting child (case 60); scheduler (lx_run_one/lx_park) marks the pend entry unused on exit (jv==1)
- [x] Guardian council (docs/guardian_councils/guardian_council_zombie_reaper_v3.142.md) — unanimous, cow2-gated zombie table
- [x] Back up linuxabi.c -> backups/linuxabi.c.v3.142.bak BEFORE editing
- [x] linuxabi.c: NEW g_lx_zt[8]{pid,status} + g_lx_zt_n; case 60 cow2 branch PUSHES {tid,a0} to the table (was: single g_lx_zpid/zstatus/zreaped write); case 61 cow2 branch drives lx_run_one until a pid-matched (a0; <=0=any) zombie appears, pops it (shift-down), reaps, returns pid, else -10; the non-cow2 (vfork) single-zombie branch UNCHANGED; g_lx_zt_n=0 added to both reset paths
- [x] wmcc2.c (clone of wmcc: 2 cow2 children stream into 2 windows, but the parent now asserts w1==pid1 AND w2==pid2 AND recovered exit codes e1==5 e2==6) + build.sh recipe + build_all.sh staging
- [x] qwmcc2.ps1 (serial, port 55746) + qwmcc2_shot.ps1 (screendump, ports 55748/55750)
- [x] Build clean: build_efi.sh (BOOTX64.EFI 764928 bytes) + build_all.sh (staged wmcc2) + fetch_node.sh (node+claude+rg re-staged after ESP wipe)
- [x] VERIFIED `linux cow2:/wmcc2`: `wmcc2-17 both-children-reaped w1=pid1 w2=pid2 e1=5 e2=6 gA=3 gB=3` + exit 0 (BOTH children forked separate cr3 pid2/pid3, both streamed 3 lines, BOTH reaped with correct exit statuses)
- [x] SCREENSHOT delivered: two windows streaming (A0/A1/A2 top, B0/B1/B2 bottom)
- [x] NO regression (single-probes, kernel change so verified broadly): qwmcc wmcc-17 (v3.141 streaming), qforkcow3b two-concurrent-children, qforkcow3exec, qnode True/True, qclaudecli 2.1.112 (1st run cold-compile flake -> re-ran True), qwmstream wmstream-17
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.141.0 -> 3.142.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer) + pushed origin/master
- [x] memory file updated (cow2 multi-zombie reaper)
