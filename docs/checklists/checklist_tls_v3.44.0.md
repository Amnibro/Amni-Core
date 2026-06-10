# Checklist — v3.44.0 HTTPS/TLS over our sockets + Claude output road confirmed

- [x] Backups → `backups/fetch_node.sh.v3.44.0.bak` (no kernel src change this iter)
- [x] thello_tls.js staged (https.get to 10.0.2.2:8443, rejectUnauthorized:false) + new scripts/qnodetls.ps1 (tls_echo_server.py TLS1.3 + dhcp)
- [x] VERIFIED: **`amni-tls:200:{"echo":"GET ok","server":"amni-tls-echo"}`** — Node OpenSSL TLS 1.3 handshake + HTTP-over-TLS over Amni-Core's from-scratch TCP, radar clean (425 only), exit 0. The encrypted transport Claude Code's OAuth/API ride. (No kernel change needed — getrandom/socket/connect/epoll already serve it.)
- [x] DEFINITIVE: bundle stdout trap (CJS -r poll-wrapping process.stdout.write every 1ms) → TRAP:loaded but **BUNW never fires** → Claude Code's JS bundle NEVER calls process.stdout.write → uses a Bun-only output sink (Bun.write/FileSink) that no-ops on plain Node. ⇒ the road to a working Claude Code is the NATIVE 2.1.170 binary (it IS Bun) via a paging-window loader, NOT the JS bundle.
- [x] run_tests ALL GREEN; boot_smoke PASS
- [x] Regressions ALL GREEN: flagship all-four, qnodenet http200, **qnodetls https200 (reproduced)**, qdyn muslthread, qpoll
- [x] changelog + node_plan + arch-map + memory + USB (696832 B) + commit/push
- Next (v3.45.0): the **paging-window native loader** — map the native ET_EXEC 2.1.170's 0x200000 linked range to fresh phys pages (substrate owns paging post-kgo; investigate ksubstrate / S-phase remap primitive) → run the native Claude Code as-is → --version/OAuth.
