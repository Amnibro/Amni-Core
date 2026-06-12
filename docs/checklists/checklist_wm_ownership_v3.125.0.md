# Checklist — v3.125.0: per-process window ownership + auto-close on exit

- [x] Scan: v3.124 close verb exists but windows leak in g_wins on exit; current-owner = g_lx_cur_idx>=0 ? g_lx_pend[idx].tid : 1 (case 186 uses it); api hooks via amni_kernel_api_t
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_ownership_v3.125.md)
- [x] Back up revert targets (backups/{efi_syscalls.c,efi_main.c,linuxabi.c,exec.h,efi_syscalls.h}.v3.125.bak)
- [x] exec.h: amni_kernel_api_t += wm_set_owner(int), wm_close_owner(int)
- [x] efi_syscalls.c: g_wins[].owner field + g_wm_cur_owner (default 1) + amni_wm_set_owner + present tags g_wins[id].owner=g_wm_cur_owner + amni_wm_close_owner(o) (close all used windows with that owner + pass focus + wm_composite) + api population
- [x] efi_syscalls.h: declare amni_wm_set_owner + amni_wm_close_owner
- [x] linuxabi.c: case 16 sets owner from current pid before sys_fb_ioctl; case 60 forkstyle child-exit branch calls wm_close_owner(child tid) before amni_longjmp_cr3 (one additive pointer-guarded call)
- [x] wmown.c (cow2 fork: parent present A green owner 1; child present B red owner=tid + exit; parent reap; readback B-loc != red, A-loc == green) + build.sh recipe + build_all.sh staging
- [x] qwmown.ps1 (serial cow2:/wmown, port 55676) + qwmown_shot.ps1 (screendump, ports 55677/55678)
- [x] Build clean (kernel build_efi.sh; wmown built+staged)
- [x] VERIFIED `linux cow2:/wmown`: wmown-17 child-window-auto-closed-on-exit parent-kept + exit 0 (child window B auto-closed on child exit; parent window A kept green)
- [x] SCREENSHOT delivered: only the green parent window A remains; the red child window B is gone
- [x] NO regression (single-probes): concurrent fork qforkcow3/3b/3exec(re-run; 1st False=flake)/3fb/3win all True; wmclose-17; clockwin-17; node True/True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.124.0 -> 3.125.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (owner tagging + auto-close-on-exit + api hooks)
