# Checklist — v3.183.0: node DNS resolution (named-host HTTPS)

- [x] Scan: v3.182 = node HTTPS to a direct IP; next = DNS-NAMED host (api.anthropic.com is named). Test node https.get to a hostname, close the gaps
- [x] Walked the failure ladder: ENOTSOCK (UDP connect) -> ENOSYS bind(49) -> timeout (UDP not readable) -> EAI_AGAIN + ENOSYS recvmsg(47) -> UNABLE_TO_GET_ISSUER_CERT_LOCALLY (TLS handshake to the named host succeeded; CA chain = next step)
- [x] Guardian council (docs/guardian_councils/guardian_council_nodedns_v3.183.md) — unanimous, all fixes gated to UDP/DNS-client paths
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.183.bak + linuxabi.c -> backups/linuxabi.c.v3.183b.bak BEFORE editing
- [x] efi_syscalls.c FIX 1: efi_sys_connect -- for FK_UDP store the peer (size=(ip<<16)|port) + return 0 (was -88/ENOTSOCK); TCP connect untouched
- [x] efi_syscalls.c FIX 2: efi_sys_sendto -- for FK_UDP with addr==NULL use the stored connected peer (was -22); explicit-addr + TCP unchanged
- [x] efi_syscalls.c FIX 3: efi_fd_readable -- FK_UDP -> 1 (readable) so c-ares epoll calls recvfrom (the recv backend amni_net_udp_recvfrom polls the wire up to 200 iters)
- [x] linuxabi.c FIX 4: case 49 bind -> 0 (no-op success, joins setsockopt 54/shutdown 48); case 47 recvmsg + case 46 sendmsg implemented for single-iovec -> route to sys_recvfrom/sys_sendto (fill msg_namelen=16)
- [x] thello_cahttps.js (fetch_node.sh): https.get example.com rejectUnauthorized:false; marker nodedns-17 status + ok; qnodedns.ps1 (outbound qemu)
- [x] Build clean: build_efi (BOOTX64.EFI 795136) + build_all + fetch_node
- [x] VERIFIED `node /thello_cahttps.js`: `nodedns-17 dns-resolved-named-https status=200 host=example.com bytes=559 ok=17` + exit 0 = node RESOLVED example.com over UDP DNS (slirp 10.0.2.3) + connected + TLS handshake + fetched the real page BY NAME
- [x] NO regression: qnode True/True + qnodeapp nodeapp-17 + qnodenet (http 200) + qnodewan nodewan-17 + TLS qforkexec7/9 (C-prog TLS) all green
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.182.0 -> 3.183.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = rejectUnauthorized:false validated DNS+named-host+TLS+response; CA-pinned chain validation [UNABLE_TO_GET_ISSUER_CERT_LOCALLY] = node's CA bundle, next step) + pushed origin/master
- [x] memory file updated
