# Guardian Council — v3.101.0: the cow: launcher runs NODE doing a real TLS/HTTPS request (the gate to api.anthropic.com)

Question: prove that node, launched as an isolated cow: child, can complete a REAL TLS/HTTPS request end-to-end — the exact network path real Claude Code uses to reach api.anthropic.com. The launcher already runs node + crypto; this ties it to the network.

## Architect
node's https client = TLS handshake (the crypto proven in v3.100) over a TCP socket (g_lx_api sys_socket/connect/sendto/recvfrom/poll). The OS network path (e1000 + dhcp + the socket syscalls) already works for the DIRECT `linux /usr/bin/node /thello_tls.js` (verified: amni-tls:200 against the python HTTPS echo server). So this rung is the launcher composition: cow: child execs node, node uses the SAME network stack under child CR3 g_win3 (the socket fds + network buffers are kernel-side via g_lx_api, address-space-independent). VERDICT: a test program only — forkexec7.c execve node /thello_tls.js — no new kernel mechanism.

## Sentinel
ZERO kernel change (linuxabi.c / efi_main.c untouched) -> zero regression risk; EFI binary behaviorally identical to v3.100. The probe must replicate qnodetls.ps1's environment: start the python TLS echo server (:8443, build/untrusted cert), QEMU with e1000 netdev, send `dhcp` before the launch, big drain (85 s) for node + TLS. Keep forkexec7 single-probe-only (needs the host TLS server + ~80 s); the dynamic-exec path stays guarded by forkexec3/4 in qreg. Verify boot + direct node + qreg unchanged.

## Scholar
thello_tls.js: https.get to 10.0.2.2:8443 (the QEMU host gateway), rejectUnauthorized:false (the python server's self-signed cert). A 200 response (amni-tls:200:{...}) proves the FULL chain ran in the cow child: socket → connect → TLS ClientHello/handshake (ECDHE + cert parse + key exchange + symmetric crypto) → encrypted GET → decrypt response → parse JSON. That is precisely the machinery a real api.anthropic.com call needs (only the endpoint + a trusted cert chain differ). node still ENOSYS 425 (io_uring) + falls back — benign.

## Engineer
Surface: programs/forkexec7.c + build.sh + build_all staging + qforkexec7.ps1 (port 55627, python TLS server, e1000, dhcp, 85 s drain). No .c kernel edit. Reuses qnodetls.ps1's server/cert/netdev setup.

## Pathfinder
TLS/https is THE gate to real Claude Code networking — every API call rides it. Proving a cow-launched isolated node child completes a real TLS handshake + encrypted request + response means the launcher now carries a network-and-crypto-capable runtime that can reach a real HTTPS endpoint. The remaining distance to api.anthropic.com is a trusted cert chain + the real CLI entry, not the transport.

## Decision
UNANIMOUS: demo on the v3.97-100 path with forkexec7.c (no kernel change), single-probe (needs host TLS server). VERIFIED `linux cow:/forkexec7` → amni-tls-start → amni-tls:200:{"echo":"GET ok",...} (node completed a real TLS handshake + https GET in the COW child) + forkexec7-prog-17 launched, exit 0 (benign ENOSYS 425). kernel unchanged, boot_smoke PASS, direct node + qreg green. Shipped v3.101.0.
