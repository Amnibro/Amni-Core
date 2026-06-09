# Guardian Council — v3.23.0 UDP datagram sockets + real DNS + guest subdir paths (Node arc getaddrinfo foundation)

**Task:** (1) SOCK_DGRAM sockets + sendto/recvfrom over the in-kernel UDP (real DNS to 10.0.2.3:53). (2) Make guest absolute/subdir paths resolve (`/etc/resolv.conf`) by converting `/`->`\` in efi_path_wide. (3) Stage `/etc/resolv.conf`+`/etc/hosts`. Verify live; this is the getaddrinfo foundation Claude Code needs to resolve api.anthropic.com. boot_smoke green; suite >=5399.

## Architect
Distinguish UDP from TCP at socket() by `type&0xff`: SOCK_DGRAM(2) -> new `FK_UDP` kind + a kernel UDP slot table `gUdps[4]` (ephemeral sport, gateway MAC); SOCK_STREAM(1) keeps the TCP slot. `sendto(44)`/`recvfrom(45)` unify through new `sys_sendto`/`sys_recvfrom` that branch on fd kind — TCP ignores the address (connected send/recv, so linuxsock/linuxpoll keep working), UDP parses the dest sockaddr and rides `net_send_udp`. recvfrom demuxes inbound UDP by our sport. **Approve.**

## Sentinel
Honest + non-regressing. The TCP send/recv path is preserved (kind-routed). UDP recvfrom is bounded (no infinite block); single active UDP socket for this rung (multi noted as follow-up). resolv.conf staging is only meaningful if the path actually resolves — hence the `/`->`\` fix, verified by the guest reading the file back, not assumed. No faked DNS. **Approve.**

## Scholar
x86-64: sendto(fd,buf,len,flags,dest*,addrlen) — dest is a4; recvfrom(fd,buf,len,flags,src*,addrlen) — src is a4. sockaddr_in: [0..1]=family(2), [2..3]=port BE, [4..7]=ipv4 BE. DNS query = existing dns_build_query (A record). efi_path_wide strips leading `./`, prefixes `\EFI\amni\programs\`; converting `/`->`\` in the suffix makes `etc/resolv.conf` a real subdir path the EFI SFS Open walks. Existing single-name opens (no `/`) are unaffected. **Approve.**

## Engineer
exec.h += sys_sendto/sys_recvfrom; efi_syscalls.h ctx += udp_socket/udp_sendto/udp_recvfrom/udp_close; efi_main.c += gUdps + amni_net_udp_new/sendto/recvfrom/close + ctx wiring; efi_syscalls.c += FK_UDP, socket() dgram branch, efi_sys_sendto/recvfrom, close branch, efi_path_wide `/`->`\`, api hooks; linuxabi 44/45 -> sendto/recvfrom. New linuxudp.c (DNS query + read /etc/resolv.conf) + build.sh + build_all.sh staging (incl etc/resolv.conf, etc/hosts) + qudp.ps1. suite incl test_linuxabi green. **Approve.**

## Pathfinder
DNS is squarely on the critical path: Claude Code can't reach api.anthropic.com without name resolution. UDP datagram sockets + a readable /etc/resolv.conf are exactly what musl getaddrinfo needs; landing them (verified by a real DNS answer + a readable resolv.conf) is concrete forward motion, with the remaining getaddrinfo glue honestly scoped. **Approve.**

## Verdict
**5/5 APPROVE.** SOCK_DGRAM + sendto/recvfrom over in-kernel UDP (real DNS) + `/`->`\` path fix + staged resolv.conf/hosts; verify live (real DNS answer + guest reads resolv.conf); don't regress TCP. boot_smoke green; suite >=5399.
