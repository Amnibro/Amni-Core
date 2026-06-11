# Checklist — v3.101.0: the cow: launcher runs NODE doing a real TLS/HTTPS request (gated cow:)

- [x] Scan node_plan.md (v3.100 node-crypto; TLS = next gate toward api.anthropic.com)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.101.md)
- [x] Back up revert targets (backups/linuxabi.c.v3.101.bak, efi_main.c.v3.101.bak) — NOT edited (capability demo)
- [x] Confirm TLS already works DIRECT: qnodetls.ps1 -> amni-tls:200 (node full handshake to python HTTPS echo server, e1000+dhcp)
- [x] programs/forkexec7.c: fork -> child execve("/usr/bin/node", {"node","/thello_tls.js"}) -> parent wait4 -> forkexec7-prog-17 launched
- [x] programs/build.sh + scripts/build_all.sh: build + stage forkexec7
- [x] scripts/qforkexec7.ps1: single-probe (port 55627, python TLS server + e1000 netdev + dhcp + 85s drain)
- [x] Build clean + fetch_node.sh
- [x] VERIFIED qforkexec7.ps1: launched=True tls-status=200 -- amni-tls-start + amni-tls:200:{"echo":"GET ok",...} (node TLS handshake + https GET in the COW child), exit 0 (benign ENOSYS 425)
- [x] NO kernel .c change (socket/TLS path already implemented) -> zero regression risk
- [x] boot_smoke PASS
- [x] node direct green (qnode.ps1 True/True)
- [x] forkexec7 single-probe-only (needs host TLS server + ~80s; dynamic-exec path guarded by forkexec3/4); qreg unchanged
- [x] full qreg ALL-REG-PASS (unchanged from v3.100)
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.100.0 -> 3.101.0
- [x] commit + push origin/master
