# Checklist — Named AF_UNIX sockets (v3.193.0)

Goal: real `socket(AF_UNIX)` + `bind`/`listen`/`connect`/`accept` BY PATHNAME — the X11/D-Bus rendezvous prerequisite. No X11 protocol yet (next rung).

- [x] Recon: efi_syscalls.c socket/pipe model (FK_UNIX = pipe_idx write + evcount read over g_pipes), dispatch cases
- [x] Backup efi_syscalls.c, exec.h, linuxabi.c -> backups/*.v3.193.0.bak
- [x] Guardian council (docs/guardian_councils/guardian_council_named_unix_sockets.md)
- [x] exec.h: add sys_bind/sys_listen/sys_accept/sys_connect_unix to amni_kernel_api_t
- [x] efi_syscalls.c: g_unixln path->listener registry (+ backlog queue of pipe-pairs)
- [x] efi_sys_socket: allow domain==1 (AF_UNIX) -> unconnected FK_UNIX
- [x] efi_sys_bind / efi_sys_listen / efi_sys_connect_unix / efi_sys_accept
- [x] efi_fd_readable: listening unix fd readable when its connect queue is non-empty
- [x] api table wired (sys_bind/listen/accept/connect_unix)
- [x] linuxabi dispatch: split bind(49); add listen(50), accept(43)/accept4(288); connect(42) AF_UNIX branch
- [x] Proof programs unixsock.c (loopback) + unixsockc.c (two procs by name); build.sh + build_all.sh stage
- [x] Build clean (EXIT=0)
- [x] VERIFY unixsock -> "unixsock-ok-17 named-socket bind-listen-connect-accept", code 0, ENOSYS none
- [x] VERIFY unixsockc -> "unixsockc-ok-17 two-procs-rendezvous-by-name", code 0, ENOSYS none
- [x] REGRESSION boot_smoke PASS; sockpairtest (socketpair) "sockpair-ok-17"; INET connect path unchanged
- [x] changelog.md + master checklist updated; commit + push v3.193.0
