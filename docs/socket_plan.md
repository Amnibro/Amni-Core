# Socket syscalls -> in-kernel TCP/TLS: implementation plan (2026-06-09)

## Done (v2.84.0) — verified socket-layer scaffolding
- `socket(41)` -> a real `FK_SOCKET` fd (AF_INET/SOCK_STREAM); `setsockopt(54)`/`getsockopt(55)` -> 0.
- Pure, host-tested `amni_linux_parse_sockaddr` (sockaddr_in: family@0 LE, port@2 BE, ip@4 BE).
- `connect(42)` parses the sockaddr and honestly returns `-ENETUNREACH (-101)` (pump not wired).
- Verified in-VM: `linux linuxnet` -> socket() fd 3, connect(10.0.2.2:80) -> -101, clean exit.

## CONFIRMED (v2.85.0) — the transport is REAL and works
- Ran `scripts/qnet_test.ps1` (QEMU + e1000 user-net): the OS **`dhcp`** got `10.0.2.15` assigned,
  **`nslookup example.com`** resolved (DNS task done), **`arpcache`** shows the gateway
  `10.0.2.2 -> 52:55:0a:00:02:02`. So the net stack does real DHCP/DNS/ARP over a real NIC. Worth wiring.
- The default `qshot_serial.ps1` has **no NIC** (so the v2.84 linuxnet run had no network anyway).
  New `scripts/qshot_net.ps1` = qshot + `-netdev user,id=n0 -device e1000,netdev=n0` for testing the
  Linux personality WITH networking. Verified: `linux linuxnet` runs in it (socket() fd 3, connect -101).
- The actual working net code is **hand-rolled in `src/kernel/efi_main.c`**: `net_send(pkt,len)` (SNP
  transmit), `net_recv(buf,sz,*len)` (SNP receive, non-blocking), ARP/ICMP/DHCP/DNS helpers, driven by
  the **main loop's net poll** (calls net_recv + processes frames each frame). `gSNP`/`gNetUp`/`gMyIp`/
  `gMyMac` are the globals. (The `src/networking/*.c` netstack/tcp may be a separate/parallel impl.)

## The in-kernel net stack (found)
- `include/amni_core/netstack.h`: BSD-like API — `netstack_socket/bind/connect/send/recv/close`,
  `netstack_get_socket`, over a `netstack_t` (local_ip + mac).
- `src/networking/{tcp,ip,arp,udp,dns,http,tls}.c` + `src/kernel/https_client.c` (amni_https_request/
  advance) drive real DNS->TCP->TLS (the OS web-fetch/HTTPS shell commands).
- TCP is a state machine pumped by the NIC driver loop (amni_netdrv RX -> ip_input -> tcp_input;
  tx via netstack_send -> NIC). Output/processing happens in the OS main loop.

## The core challenge
A Linux guest runs **synchronously inside the `linux` shell command**, so the OS main loop (which
polls the NIC + advances TCP) is **paused** while the guest blocks. So `connect/send/recv` must
**pump the net loop themselves**: in a bounded loop, poll the NIC (RX), feed `ip_input`/`tcp_input`,
flush TX, and advance the TCP/TLS state machine until the operation completes or a timeout elapses.

## Next-pass plan
1. Find/confirm the single "advance the net stack one tick" entry point (NIC poll + ip/tcp input +
   tx flush) the main loop uses; expose it as a callable `amni_net_pump(delta_ms)` if not already.
2. Wire the global `netstack_t` (or the https_client ctx) into `gSyscallCtx` so efi_syscalls can use it.
3. `efi_sys_connect(fd, ip, port)`: `netstack_connect` then pump until ESTABLISHED or timeout(~3s);
   store the sid in the fd slot. Return 0 on success, `-ETIMEDOUT`/`-ECONNREFUSED` honestly otherwise.
4. `send`/`write` on a socket fd: `netstack_send` + pump to flush. `recv`/`read`: pump + `netstack_recv`
   (return bytes; 0 on clean close; block-with-timeout while empty).
5. C fixture: socket+connect to QEMU user-net host (10.0.2.2) running a tiny TCP/HTTP server (like
   `scripts/qfetch_https.ps1`'s openssl s_server) -> send a GET -> recv bytes -> MILESTONE (real TCP
   from the Linux personality). Then TLS (reuse the in-kernel TLS) for HTTPS -> a JS fetch helper.

## Why this matters
This is the north-star **telemetry** enabler: once a Linux/JS program on Amni-Core can open a TCP/TLS
connection and exchange bytes, it can POST to an API and read the response — the foundation for Claude
running on the OS and reporting/acting. It reuses the crypto/TCP/TLS we already built and verified.
