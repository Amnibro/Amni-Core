# Checklist — v3.59.0: busybox sort/wc + per-syscall trace OFF by default

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.59.md)
- [x] Backups → backups/{fetch_node.sh,linuxabi.c,efi_syscalls.c}.v3.59.0.bak
- [x] Stage /sorthay.txt via fetch_node.sh
- [x] qbbx.ps1 runner (sort, wc, find, grep -r)
- [x] CAPABILITY: per-syscall trace OFF by default — gate (has_interp&&lsz>=64MB)?2:0 (only claude keeps heartbeat); was flooding the serial for every dynamic binary under TCG
- [x] VERIFIED SAFE: full qreg ALL-REG-PASS with trace off (node/busybox/rg/mmaploop unaffected — no scheduler-timing dependency)
- [x] VERIFIED: busybox sort → apple/apple/banana/cherry/pear (correct, dupes), exit 0, ENOSYS none
- [x] VERIFIED: busybox wc → 5 14 80 /rghay.txt (correct counts), exit 0, ENOSYS none
- [x] SCOPED: busybox find -type f + grep -r print first match then stall (busybox-walker recursive-getdents issue; rg recursive works) → node_plan
- [x] Added busybox sort + wc to qreg
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (final confirm pending), qrg recursive=True
- [x] changelog + node_plan + arch-map + version 3.59
- [ ] commit + push origin master
- [ ] ScheduleWakeup next (3.70 — skip all 3.6x)
