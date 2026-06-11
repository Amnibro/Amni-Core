# Checklist — v3.104.0: VERIFIED TLS (rejectUnauthorized:true 200) + statx st_size fix

- [x] Scan node_plan.md (v3.103 RTC clock; verified TLS needs a proper CA)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.104.md)
- [x] Back up revert targets (backups/linuxabi.c.v3.104.bak, fetch_node.sh.v3.104.bak)
- [x] scripts/gen_amni_pki.sh: openssl ROOT CA (CA:TRUE) + SERVER cert signed by it, SAN=IP:10.0.2.2; build/amnipki/{ca,server}.{crt,key}; chain verifies + SAN confirmed on host
- [x] fetch_node.sh: stage build/amnipki/ca.crt -> ESP /amni_ca.crt; thello_tls2.js reads /amni_ca.crt via fs + rejectUnauthorized:true + ca:[ca] (full verification, SAN matches IP)
- [x] forkexec9.c: child execve node /thello_tls2.js; qforkexec9.ps1 serves build/amnipki/server.*
- [x] FOUND (deep) bug: node fs.readFileSync read only 24/25/26/27 bytes (INCREMENTING = inode counter) -> ROOT CAUSE: statx(332) wrote stx_ino@40 + stx_size@48, but real struct statx has stx_ino@32 + stx_size@40 -> node read stx_size from offset 40 = the inode -> every FAT-file read truncated to the inode number
- [x] FIX: linuxabi.c case 332 -> stx_ino@32, stx_size@40 (fstat 5 + newfstatat 262 use struct stat st_size@48, already correct)
- [x] Build clean
- [x] VERIFIED qforkexec9.ps1: node fs.readFileSync now full (ca=1154, unt=1162, thello_tls.js=436) -> amni-tls2:200 (rejectUnauthorized:true, full cert-chain + SAN hostname validation) + forkexec9-prog-17 launched, exit 0 = the full api.anthropic.com security model
- [x] NO regression: boot_smoke PASS; node green (True/True); TLS handshake forkexec7 still amni-tls:200; statx fix is strictly correct (matches the real kernel struct)
- [x] forkexec9 single-probe-only (needs host TLS server + proper PKI); build/untrusted + forkexec7/qnodetls (rejectUnauthorized:false) untouched + still 200
- [x] full qreg ALL-REG-PASS (node fs-roundtrip + busybox + rg all use stat)
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.103.0 -> 3.104.0
- [x] commit + push origin/master
