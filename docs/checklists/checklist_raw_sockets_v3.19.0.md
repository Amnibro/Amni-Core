# Checklist — v3.19.0 Raw POSIX TCP sockets (Node arc rung 1)

- [x] docs/node_plan.md (committed Node-arc roadmap + rung order + honest status)
- [x] exec.h amni_kernel_api_t: + sys_connect/sys_send/sys_recv
- [x] efi_syscalls.h ctx: + tcp_connect/tcp_send/tcp_recv/tcp_sclose fn-ptrs
- [x] efi_main.c: gSock (single active socket) + amni_net_sock_connect/send/recv/close over in-kernel TCP (ARP+SYN/SYN-ACK/ACK / PSH / poll-recv+ACK / FIN); wired into gSyscallCtx
- [x] efi_syscalls.c: efi_sys_connect/send/recv (call ctx->tcp_*); FK_SOCKET routed in efi_sys_write->tcp_send, efi_sys_read->tcp_recv, close->tcp_sclose; api hooks wired
- [x] linuxabi.c: case 42 connect->sys_connect; 44 send->sys_send; 45 recv->sys_recv
- [x] programs/linuxsock.c (raw socket/connect/send/recv/close HTTP GET) + build.sh + build_all.sh staging
- [x] Guardian council (5/5) + backups *.v3.19.0.bak
- [x] build_all (clean, 667136 bytes; linuxsock built+staged)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE, scripts/qsock.ps1): host python -m http.server 8099 + dhcp + `linux linuxsock` -> socket() fd, connect(10.0.2.2:8099)->0, send() GET, recv() returned the REAL HTTP directory listing (changelog.md/docs/src/tests...), 1292 bytes over a RAW POSIX socket (socket/connect/send/recv), close+exit 0. connect=0/HTTP-response/bytes-received all true
- [x] changelog + arch-map + memory
- [x] version bump -> 3.19.0
- [x] refresh USB D:
- [x] commit + push origin/master
