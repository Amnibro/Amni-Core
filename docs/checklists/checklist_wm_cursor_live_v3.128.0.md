# Checklist — v3.128.0: a terminal cursor + live cross-process streaming proof

- [x] Scan: lx_park/lx_run_one confirm cooperative ping-pong (parent yield -> child slice -> park -> parent) works; wm_render is the console paint
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_cursor_live_v3.128.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.128.bak)
- [x] efi_syscalls.c: wm_render draws a 7x8 fg block cursor at the end of the last line (used by PUTS + WRITE)
- [x] Build clean (kernel build_efi.sh); cursor verified NOT to regress wmterm (top0=19/top1=38) or wmpipe (rows=6)
- [x] wmlive.c (cow2 fork: child writes 8 "evN log\n" lines to a pipe + yields each; parent drains incrementally got + collects bl + reaps) + build.sh recipe + build_all.sh staging
- [x] qwmlive.ps1 (serial cow2:/wmlive, port 55688) + qwmlive_shot.ps1 (screendump, ports 55689/55690)
- [x] VERIFIED `linux cow2:/wmlive`: wmlive-17 child-streamed-8-lines-via-pipe got=8 rows=2 + exit 0 (8 lines streamed child->pipe->parent across cooperative yields; content "ev0 log" confirmed via serial dump; child reaped st=7)
- [x] HONEST FINDING documented: full incremental console render across the cow2 CR3 ping-pong is quirky (g_wtext not accumulating like g_pipes -> rows=2 not 6) -> parked frontier; the STREAMING pipeline is solid (got=8)
- [x] SCREENSHOT delivered: console (wmpipe) with the block cursor after "L8hh"
- [x] NO regression (single-probes): wmterm-17, wmtext-17, wmclose-17, wmown-17, wmdrag-17, node True/True, boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.127.0 -> 3.128.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (cursor + live-streaming proof + cow2-render quirk finding)
