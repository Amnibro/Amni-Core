# Checklist — v3.98.0: fork+exec launcher runs BUSYBOX (real-app milestone, gated cow:)

- [x] Scan node_plan.md (v3.97 dynamic-exec; busybox is ET_DYN ld-musl, same path)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.98.md)
- [x] Back up revert targets (backups/linuxabi.c.v3.98.bak, efi_main.c.v3.98.bak) — NOT edited (capability demo)
- [x] Confirm busybox e_type == ET_DYN (0x0003) -> PIE -> v3.97 dynamic path handles it
- [x] programs/forkexec4.c: fork -> child execve("/bin/busybox", {"busybox","echo","cowbb17",0}) -> parent wait4 -> forkexec4-prog-17 launched
- [x] programs/build.sh + scripts/build_all.sh: build + stage forkexec4
- [x] scripts/qforkexec4.ps1: single-probe (port 55623, 18s drain) -> cowbb17 + forkexec4-prog-17 launched
- [x] Build clean
- [x] VERIFIED qforkexec4.ps1: launched=True exec-ran=True (busybox echo ran), exit 0, ENOSYS none
- [x] NO kernel .c change (git status src/ include/ empty) -> zero regression risk
- [x] boot_smoke PASS
- [x] node green (qnode.ps1 True/True)
- [x] qreg.ps1: add `linux cow:/forkexec4` + $forkexec4 check + ALL-REG-PASS aggregation (node LAST)
- [x] full qreg ALL-REG-PASS
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.97.0 -> 3.98.0
- [x] commit + push origin/master
