# Guardian Council — v3.104.0: VERIFIED TLS (rejectUnauthorized:true 200) + the statx st_size bug fix

Question: complete verified TLS (the full api.anthropic.com security model) — node validating a real cert chain + hostname. Build a proper PKI (CA + SAN server cert), trust the CA in node, get a clean rejectUnauthorized:true 200.

## Architect
A proper test PKI: a ROOT CA (CA:TRUE) + a SERVER cert signed by it with SAN=IP:10.0.2.2 (so node's hostname check on the IP passes). Serve the server cert; deliver the CA to node. node then does the full chain+hostname validation. VERDICT: scripts/gen_amni_pki.sh (openssl) creates build/amnipki/{ca,server}.{crt,key}; the host TLS echo server presents server.crt; the CA stages to the ESP; node loads it.

## Sentinel (the bug)
First attempts failed UNABLE_TO_VERIFY_LEAF_SIGNATURE; diagnostics showed node read only 24/25/26/27 bytes of every file via fs.readFileSync — INCREMENTING numbers = the inode counter (g_ino++). ROOT CAUSE: the statx (332) handler wrote stx_ino at offset 40 and stx_size at offset 48, but the REAL `struct statx` has stx_ino @32 and stx_size @40. So node (musl uses statx) read stx_size from offset 40 = the OS's inode → every readFileSync buffer was sized to the inode, truncating the file. This is a GENERAL node-fs correctness bug (fstat case 5 + newfstatat 262 use struct stat with st_size @48, which were already correct — only statx was wrong). FIX: stx_ino @32, stx_size @40. Verify nothing regressed (boot/node/busybox/rg/the node fs-roundtrip all use stat).

## Scholar
With the clock right (v3.103), the chain valid (CA signs server), the SAN matching 10.0.2.2, and the CA fully readable, node's rejectUnauthorized:true succeeds: it builds leaf→CA, verifies signatures + validity dates, checks the SAN against the connect IP → 200. That is exactly the validation a real api.anthropic.com call performs (only the endpoint + the real CA chain differ). NODE_EXTRA_CA_CERTS-at-startup was flaky in the OS; reading the CA via fs + the `ca:` option is the reliable, equivalent path (and it also exercised — and exposed — the statx bug).

## Engineer
Surface: linuxabi.c case 332 offsets (2 numbers); scripts/gen_amni_pki.sh (new); fetch_node.sh (stage build/amnipki/ca.crt → /amni_ca.crt + thello_tls2.js reads /amni_ca.crt via fs, rejectUnauthorized:true, ca:[ca]); programs/forkexec9.c (cow-execs node /thello_tls2.js); qforkexec9.ps1 (serves build/amnipki/server.*). build/untrusted + forkexec7/qnodetls (rejectUnauthorized:false) untouched and still 200.

## Pathfinder
This closes the verified-TLS arc: a cow-launched node child does a FULL, real cert-chain + hostname validation and gets a 200 — the literal security model Claude Code uses for api.anthropic.com. And the statx fix repairs node's file reading across the board (every readFileSync of a real file was silently truncated) — load-bearing for the real CLI (which reads config/JS/certs constantly).

## Decision
UNANIMOUS: ship the statx fix + verified TLS. VERIFIED: node fs.readFileSync now returns full sizes (ca=1154, unt=1162); `linux cow:/forkexec9` → amni-tls2:200 (rejectUnauthorized:true) + forkexec9-prog-17 launched, exit 0. boot_smoke PASS, node green, TLS handshake (forkexec7) still 200. Shipped v3.104.0.
