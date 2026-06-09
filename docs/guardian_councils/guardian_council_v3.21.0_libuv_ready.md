# Guardian Council — v3.21.0 libuv-readiness rung (Node arc rung 1 follow-ups + rung 4)

**Task:** Make the Linux personality's sockets libuv-ready: (A) MULTI-SOCKET (per-slot state table, >1 concurrent socket), (B) NON-BLOCKING (O_NONBLOCK via fcntl/SOCK_NONBLOCK -> recv returns EAGAIN -11), (C) EPOLL-ON-SOCKET (epoll_wait reports EPOLLIN when a socket has RX). Prove with programs/linuxpoll.c: 2 non-blocking sockets driven by epoll, both deliver. boot_smoke green; suite >=5399.

## Architect
The single `gSock` becomes `gSocks[NSOCK]`. The fd<->socket binding stays in efi_syscalls.c (store the kernel slot id in `g_files[fd].pipe_idx`, mirroring FK_EPOLL/FK_PIPE). The ctx fn-ptrs gain a `sid` arg (`tcp_socket(nb)`/`tcp_connect(sid,..)`/`send`/`recv`/`poll`/`setnb`/`sclose`). A single demuxing pump (`net_sock_demux`) is the right call: `net_check_tcp` drops non-matching packets, so per-socket polling would starve siblings — instead parse once, route payload to the owning slot's RX buffer by 4-tuple, ACK. **Approve.**

## Sentinel
Honest + bounded. Non-blocking recv must return real EAGAIN (-11), not fake 0 — so efi_sys_recv must stop masking negatives. Blocking path stays bounded (no infinite loop). RX buffer is fixed (SRXCAP) with forward-copy compaction (dst<src, safe). No new allocation. boot_smoke is the gate; sockets are behind the Linux personality, can't regress boot. **Approve.**

## Scholar
Linux ABI constants: SOCK_NONBLOCK=0x800, O_NONBLOCK=0x800, F_SETFL=4, F_GETFL=3, EAGAIN=11, EPOLLIN=0x001, EPOLLOUT=0x004, fcntl=72. epoll_wait already emits 12-byte events {u32 events; u64 data}; efi_fd_readable gains an FK_SOCKET branch querying tcp_poll. The demux ACKs only in-order payload (sq==ack), exactly like tcp_fetch. **Approve.**

## Engineer
Files: exec.h (+sys_fcntl), efi_syscalls.h (ctx sig change), efi_main.c (gSocks + demux + 7 fns + ctx wiring), efi_syscalls.c (socket/connect/send/recv/close/fcntl + fd_readable + api hook), linuxabi.c (case 72 -> sys_fcntl). New raw-syscall program linuxpoll.c -> programs/build.sh + build_all.sh staging. New scripts/qpoll.ps1 (mirror qsock.ps1). build_all THEN copy to D:. **Approve.**

## Pathfinder
This is the heart of libuv's event loop: non-blocking fds + epoll readiness + many sockets. Landing it means real Node's `uv__io_poll` has the substrate it needs to drive concurrent connections. Big, real, host-verifiable WITHOUT the giant Node build. **Approve.**

## Verdict
**5/5 APPROVE.** Multi-socket via slot table + single demux pump; non-blocking EAGAIN through fcntl/SOCK_NONBLOCK; epoll readiness for socket fds. Prove 2 concurrent non-blocking sockets via linuxpoll + qpoll.ps1. Report honestly. boot_smoke green; suite >=5399.
