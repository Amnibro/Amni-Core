# Guardian Council — v3.34.0: Node's libuv event loop (the `uv__io_poll` block)

## The question
`node /thello.js` reaches libuv's `uv__io_poll` and asserts `timeout != -1`. v3.33 pinned this *tentatively* on deferred clone threads. Fresh evidence (syscall trace of the actual run) overturns that: **`clone`(56) count = 0** — Node spawned **no** background threads. So there is nothing to "pump." What, then, is the main thread waiting on?

## Evidence (from build/node_serial.txt, thello.js run)
- `clone` = 0, `futex` = 1, `eventfd2` = 2, `epoll_create1` = 2, `epoll_ctl` = 2, `epoll_pwait` then the assert.
- `console.log("amni-node-js:17")` output **never appeared** → the stdout write was *queued*, not executed synchronously → Node treats stdout as a non-regular fd and flushes it through libuv's event loop (register fd for **EPOLLOUT**, write when writable).
- `efi_epoll_scan` reports only `EPOLLIN` (`*(uint32_t*)e = 1u`) and ignores `in[j].events` entirely. A fd registered for `EPOLLOUT` is **never** reported ready → main blocks forever → 8s cap → assert.
- `amni_net_sock_poll` already returns bit `4` (writable) for connected sockets — the substrate knows writability; the scan just never asked.

## Guardians
- **Architect:** The defect is in the readiness model, not the thread model. epoll must honor the registered event mask and report `EPOLLOUT`. Faithful-ABI > clever-threading. Approve the writability fix; retire the threading red herring for now.
- **Sentinel:** Must not regress `qpoll` (socket EPOLLIN). Keep the EPOLLIN path byte-identical; *add* EPOLLOUT only when `events & EPOLLOUT`. Writability for our fds is honest: writes never block (stdout→serial, sockets synchronous), so "writable" is true for valid writable fds. Guard fd<0/closed.
- **Scholar:** libuv `uv__io_poll`: after `epoll` returns 0 fds it asserts `timeout != -1`, because an infinite wait must never wake empty. The only way to wake it legitimately is to report a watched fd ready. stdout-as-stream registers EPOLLOUT. Confirmed by the missing console output + the 2 epoll_ctl.
- **Engineer:** Minimal change, one file (`efi_syscalls.c`): add `efi_fd_writable(fd)` + teach `efi_epoll_scan` the mask. Add a *gated* (g_trc) one-shot diagnostic at the about-to-block point printing watched `fd:events` — cheap, leaveable, pays for itself next time.
- **Pathfinder:** This is the leanest path that runs the real binary with no corners and no emulation — it makes our epoll *correct*, which every poll-driven Linux program (not just Node) needs. Strictly better than building a scheduler we don't yet need.

## Verdict (5–0)
Implement EPOLLOUT/writability in `efi_epoll_scan` + `efi_fd_writable`; honor the event mask; preserve EPOLLIN exactly; add a gated epoll-block diagnostic. Verify `node /thello.js` prints `amni-node-js:17` and exits clean. If a *different* watched fd turns out to be the blocker, the diagnostic names it and we iterate honestly.
