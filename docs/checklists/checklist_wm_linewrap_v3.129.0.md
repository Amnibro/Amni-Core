# Checklist — v3.129.0: console line-wrap + honest correction of the live-stream finding

- [x] Investigate v3.128 finding: per-read serial dump of wmlive showed `<n=8 ev0>` then `<n=x>/<n=0>` -> only the child's FIRST write delivers real content; got=8 counted spurious partial reads
- [x] Root cause identified: cow2 forkstyle child's multi-yield LOOP does not resume correctly across repeated park/resume (delivers iteration 1, loses the rest) -> deep cooperative-scheduler frontier, NOT a console bug
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_linewrap_v3.129.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.129.bak)
- [x] efi_syscalls.c: wm_pushline now wraps -- split a line into COLS-1 chunks, call wm_pushline1 (the old per-line push) per chunk; n==0 pushes one empty line; short lines unchanged
- [x] Build clean (kernel build_efi.sh); wrap verified NOT to regress wmterm (top0=19/top1=38) or wmpipe (rows=6)
- [x] wmwrap.c (present console; PUTS a 23-char line; assert r0>0 && r1>0 && r2==0 = wrapped to 2 rows) + build.sh recipe + build_all.sh staging
- [x] qwmwrap.ps1 (serial, port 55692) + qwmwrap_shot.ps1 (screendump, ports 55693/55694)
- [x] VERIFIED `linux /wmwrap`: wmwrap-17 long-line-wrapped-2-rows r0=47 r1=16 + exit 0
- [x] SCREENSHOT delivered: console showing "0123456789ABCDEFGHI" / "JKLM" (a 23-char line wrapped across 2 rows) + cursor
- [x] wmlive.c CORRECTED to honest single-line cross-process: child writes ONE "live17 ok\n" + yields + exits; parent reads via cooperative yield, byte-matches content, renders, reaps -> wmlive-17 child-line-crossed-pipe-to-console r0=74 + exit 0 (drops the false 8-line claim)
- [x] NO regression (single-probes): wmterm-17, wmpipe-17, wmtext-17, wmclose-17, wmown-17, node True/True, boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.128.0 -> 3.129.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (line-wrap + cow2 multi-yield child-loop bug finding + wmlive correction)
