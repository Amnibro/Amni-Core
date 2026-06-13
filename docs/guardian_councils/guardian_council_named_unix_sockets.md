# Guardian Council — Named AF_UNIX sockets (X11 connection prerequisite), v3.193.0

**Question:** What's the next steady, no-theater rung toward running a real X11 client? (master checklist bring-up ladder rung 1)

**Finding:** Real X11 clients connect to a *named* unix socket (`/tmp/.X11-unix/X0`, `DISPLAY=:0`); D-Bus and Wayland likewise. We only had `socketpair` (the guiproto rung) — `socket(AF_UNIX)` itself failed (domain!=2 → EAFNOSUPPORT), and `bind`/`listen`/`accept` were stubs/ENOSYS. So a client can't find a server by path. That is a concrete, real syscall gap on the X11 critical path — not cosmetic.

## Guardians
- **Architect:** Build named sockets on the proven `g_pipes` ring + `FK_UNIX` end model (pipe_idx=write, evcount=read) that already backs socketpair. Add a small path→listener registry with a tiny backlog of pending pipe-pairs. No new transport, just a rendezvous-by-name layer over what works.
- **Sentinel:** PROTECT-BOOTABILITY. Changes are additive: `bind` for non-UNIX fds still returns 0 (unchanged); `connect` keeps the exact INET path (extra family read only); `listen`/`accept` were ENOSYS so adding them can't regress. Verify boot_smoke + socketpair (guiproto's primitive) after.
- **Scholar:** Don't fake X11 — this rung is *only* the named-socket transport, the prerequisite. The X11 wire handshake + a real libxcb/Xlib client are the next rungs. Prove THIS rung with real data crossing a pathname-addressed connection, single-process AND cross-process.
- **Engineer:** `efi_sys_socket(AF_UNIX)` → unconnected FK_UNIX; `bind` records path in `g_unixln`; `listen` flags it; `connect`(family 1) allocates two pipes (c2s/s2c), wires the client end, enqueues the pair; `accept` dequeues → server end with the pipes swapped. `efi_fd_readable` reports a listener readable when its queue is non-empty (so poll/select works for a real server). Global kernel state (g_unixln/g_pipes) → survives the cow2 CR3 switch, so a forked child rendezvouses with the parent.
- **Pathfinder:** This unblocks BOTH L3 (X11 `/tmp/.X11-unix/X0`) and L6 (D-Bus session bus). Right rung, right order.

## Verdict (majority)
Implement named AF_UNIX sockets now. Additive, bootability-safe, on the X11 critical path. Prove with `unixsock` (loopback) + `unixsockc` (two processes by name). X11 wire protocol = next rung.
