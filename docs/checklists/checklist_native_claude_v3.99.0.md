# Checklist — v3.99.0: fork+exec launcher runs NODE (the Claude Code runtime, gated cow:)

- [x] Scan node_plan.md (v3.98 busybox; node is ET_DYN ld-musl, same v3.97 dynamic path)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.99.md)
- [x] Back up revert targets (backups/linuxabi.c.v3.99.bak, efi_main.c.v3.99.bak) — NOT edited (capability demo)
- [x] Confirm node e_type == ET_DYN (0x0003), 52 MB -> PIE -> v3.97 dynamic path handles it
- [x] programs/forkexec5.c: fork -> child execve("/usr/bin/node", {"node","/thello.js"}) -> parent wait4 -> forkexec5-prog-17 launched
- [x] programs/build.sh + scripts/build_all.sh: build + stage forkexec5
- [x] scripts/qforkexec5.ps1: single-probe (port 55624, 80s drain for node cold-compile)
- [x] Build clean + fetch_node.sh
- [x] VERIFIED qforkexec5.ps1: launched=True exec-ran=True -- ALL FOUR thello.js markers (amni-sync:17 + amni-fs:fs-roundtrip-17 + amni-node-js:17 + amni-timer:17 = fs roundtrip + event-loop timer), exit 0, one benign ENOSYS 425 (io_uring_setup, node falls back)
- [x] NO kernel .c change (git status src/ include/ empty) -> zero regression risk
- [x] boot_smoke PASS
- [x] node direct green (qnode.ps1 True/True)
- [x] forkexec5 NOT added to qreg (node-exec ~80s cold-compile; qreg already runs node once via direct path; dynamic-exec path guarded by forkexec3/4) -> single-probe-only, documented
- [x] full qreg ALL-REG-PASS (unchanged from v3.98)
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.98.0 -> 3.99.0
- [x] commit + push origin/master
