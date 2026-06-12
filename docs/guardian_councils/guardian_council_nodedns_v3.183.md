# Guardian Council — v3.183.0: node DNS resolution (named-host HTTPS)

Question: v3.182 proved node reaches the real internet over HTTPS via a direct IP. The next step toward api.anthropic.com (a NAMED host) is DNS resolution — node must resolve a hostname and fetch it over HTTPS.

## Architect
We tested `node https.get` to a HOSTNAME and walked the failures down a clear ladder. node's c-ares resolver does DNS over its OWN UDP socket (not our getaddrinfo). Each failure named the next missing piece: ENOTSOCK (connect on a UDP socket rejected) → ENOSYS bind(49) → timeout (UDP not reported readable) → EAI_AGAIN + ENOSYS recvmsg(47) → finally a real TLS handshake to the resolved host. Four small, targeted fixes unlock the whole DNS path. Vote: close the four gaps, verify node resolves a named host.

## Sentinel
Every fix is gated and minimal: (1) efi_sys_connect — for FK_UDP, store the peer + return 0 (was -88/ENOTSOCK); TCP connect untouched. (2) efi_sys_sendto — for a connected FK_UDP socket with addr==NULL, use the stored peer (was -22); explicit-addr + TCP unchanged. (3) efi_fd_readable — FK_UDP reports readable so c-ares's epoll calls recvfrom (the recv backend already polls the wire up to 200 iters); other fds unchanged. (4) linuxabi bind(49)→0 (no-op success, joins setsockopt/shutdown), recvmsg(47)/sendmsg(46) implemented for the single-iovec case routing to sys_recvfrom/sys_sendto. None makes a previously-meaningful failure succeed for a non-UDP path; the v3.181 lesson (don't flip a failure-signal) is respected — these are UDP/DNS-client paths nothing else used. Vote: YES, all gated, TCP/non-UDP byte-identical.

## Scholar
Verify host-side: `node /thello_cahttps.js` does https.get to example.com (a NAMED host) — node's c-ares resolves it over UDP (10.0.2.3 slirp DNS), connects to the resolved IP, completes the TLS handshake, and fetches the page → `nodedns-17 dns-resolved-named-https status=200 host=example.com bytes=559 ok=17` + exit 0. status=200 + a real body BY NAME proves DNS + outbound + TLS all work end-to-end. We use rejectUnauthorized:false to isolate the DNS+named-host path; CA-pinned validation hit UNABLE_TO_GET_ISSUER_CERT_LOCALLY (node's CA bundle = the honest next step). Vote: named-host 200 readback is the proof.

## Engineer
efi_syscalls.c: efi_sys_connect (FK_UDP peer-store), efi_sys_sendto (FK_UDP connected addr=NULL), efi_fd_readable (FK_UDP→1). linuxabi.c: case 49 (bind→0), case 47 (recvmsg single-iovec → sys_recvfrom, fill msg_namelen=16), case 46 (sendmsg single-iovec → sys_sendto). thello_cahttps.js (rejectUnauthorized:false) + qnodedns.ps1 (outbound qemu). Binary stays 795136 (tiny logic). Vote: four targeted fixes + one script.

## Pathfinder
DNS is the difference between "node reaches an IP" and "node reaches a NAMED service" — and every real API (api.anthropic.com) is named. node now resolves a hostname and completes HTTPS to it; that's the real-world networking shape Claude Code needs. Honest scope: rejectUnauthorized:false validated DNS+named-host+TLS+response; CA-pinned chain validation (UNABLE_TO_GET_ISSUER_CERT_LOCALLY) is the final mile (node's bundled CA store / chain reception). Vote: ship nodedns-17, log the CA-bundle next step.

## Verdict — UNANIMOUS
Ship `nodedns-17` (node resolves a DNS name and fetches it over HTTPS): four gated syscall fixes — UDP connect (peer-store), connected-UDP sendto, FK_UDP readable, bind(49)→0, recvmsg(47)/sendmsg(46) — unlock node's c-ares DNS over UDP. VERIFIED `node /thello_cahttps.js` → status=200 + 559 bytes from example.com BY NAME. All fixes gated to UDP/DNS-client paths → TCP/non-UDP byte-identical; the v3.181 failure-signal lesson respected. Honest next step: CA-pinned validation to a named host (node's CA bundle). Re-verify qnode/qnodeapp/qnodenet/qnodewan + TLS qforkexec7/9 + qreg ALL-REG-PASS. Revert to backup if anything regresses.
