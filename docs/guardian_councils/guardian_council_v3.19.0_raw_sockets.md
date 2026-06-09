# Guardian Council — v3.19.0 Raw POSIX TCP sockets (Node arc, rung 1)

**Task:** Make `socket`/`connect`/`send`/`recv`/`close` actually work in the Linux personality, backed by the in-kernel TCP — the #1 thing real Node needs for its own networking. Single active socket for this rung. Write docs/node_plan.md.

## Architect
Reuses the proven amni_net_tcp_fetch primitives (ARP→SYN/SYN-ACK/ACK, PSH send, poll-recv+ACK, FIN) split into per-call connect/send/recv/close over one socket struct (gSock). Exposed via new ctx fn-ptrs (tcp_connect/send/recv/sclose) like tcp_fetch; efi_syscalls.c routes FK_SOCKET + new api hooks (sys_connect/send/recv); linuxabi cases 42/44/45. **Approve.**

## Sentinel
Verify with a REAL raw-socket request (programs/linuxsock.c: socket()→connect()→send()→recv()→close(), raw syscalls 41/42/44/45/3) to a host `python -m http.server` — serial must show connect()→0 + the actual HTTP/1 response bytes (not the amni:// scheme). Single-socket + synchronous is an honest limitation for this rung (note multi-socket/non-blocking/epoll as follow-ups in node_plan.md). **Approve, demand the live HTTP-over-raw-socket proof.**

## Scholar
Sockaddr parse (amni_linux_parse_sockaddr) already pure + matches linuxnet. recv returns one segment (≤~1460) per call; caller loops — standard socket semantics. Edge case: recv buffer < segment truncates (note); Node uses big buffers. send chunks >1400 into segments. **Approve.**

## Engineer
6 files: exec.h (api), efi_syscalls.h (ctx), efi_main.c (gSock fns + wiring), efi_syscalls.c (impls + FK_SOCKET read/write/close routing + api), linuxabi.c (42/44/45), build.sh+build_all.sh (linuxsock). Pure-ish; suite must stay 5399/0; boot_smoke green. **Approve.**

## Pathfinder
This is rung 1 of the Node arc — real Node's networking rides raw sockets. Concrete, verifiable, on the corrected north star (run real Claude Code). **Approve.**

## Verdict
**5/5 APPROVE.** Ship raw sockets (single active, synchronous) + linuxsock.c + node_plan.md; verify live raw-socket HTTP GET against a host server; boot_smoke green.
