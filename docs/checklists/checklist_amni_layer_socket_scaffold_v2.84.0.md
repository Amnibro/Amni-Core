# Checklist — Amni-Layer/Linux: socket-layer scaffolding (toward JS networking) v2.84.0

- [x] Guardian council (brief) + backups (*.v2.84.0.bak)
- [x] SCANNED the in-kernel net stack: netstack.h (BSD-like socket/connect/send/recv), src/networking/
      {tcp,ip,dns,tls,http}.c, src/kernel/https_client.c -> documented in docs/socket_plan.md
- [x] exec.h: api += sys_socket(domain,type,proto)
- [x] efi_syscalls.c: FK_SOCKET kind; efi_sys_socket (AF_INET/SOCK_STREAM -> a socket fd); close handles
- [x] linuxabi.c: socket(41)->sys_socket; setsockopt(54)/getsockopt(55)->0; pure
      amni_linux_parse_sockaddr (family@0 LE, port@2 BE, ip@4 BE); connect(42) parses + returns
      -ENETUNREACH(-101) HONESTLY (TCP pump not wired yet)
- [x] test_linuxabi.c: socket route, setsockopt/getsockopt, sockaddr_in parse (port 443/ip 10.0.2.2),
      connect->-101 -- now 44/44
- [x] host-verify test_linuxabi (44/44)
- [x] programs/linuxnet.c (raw-syscall socket()+connect() probe); build.sh + build_all stage it
- [x] build_all OK (BOOTX64.EFI 575488 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux linuxnet` -> socket() -> fd 3, connect(10.0.2.2:80) -> -101 (parsed +
      honest ENETUNREACH), socket layer up, exit 0 (build/linuxnet.png)
- [x] docs/socket_plan.md: the net-loop-pump-during-blocking-guest challenge + the precise next-pass
      plan (pump NIC/ip/tcp in connect/send/recv, wire netstack into gSyscallCtx) -- HONEST scope
- [x] changelog + architecture-map; engineering build v2.84.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + linuxnet)
- [ ] NEXT (socket_plan.md): connect/send/recv that PUMP the in-kernel TCP stack -> real TCP bytes from
      the Linux personality -> TLS -> a JS HTTPS fetch -> telemetry
