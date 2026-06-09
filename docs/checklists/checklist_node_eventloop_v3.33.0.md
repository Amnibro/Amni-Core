# Checklist — v3.33.0 Node runs JS into the libuv event loop; pin the concurrency gap

- [x] Guardian council (5/5) + backups *.v3.33.0.bak (exec.h, efi_syscalls.c, linuxabi.c, test_linuxabi.c, fetch_node.sh)
- [x] node -e: arrived as `-e<script>` (serial dropped a space) -> use a .js FILE instead (also = what Claude Code is)
- [x] Staged thello.js (console.log("amni-node-js:"+(1+16))) via fetch_node.sh -> guest /thello.js
- [x] `linux /usr/bin/node /thello.js`: Node drives V8 init + enters libuv uv__io_poll -> Assertion `timeout != -1` (linux.c:1477)
- [x] Root cause: sys_epoll_wait ignored timeout -> returned 0 -> libuv asserts (infinite timeout must block). FIX: honor timeout -- block/pump up to timeout ms via efi_fd_readable; cap -1 at 8s (efi_epoll_scan + efi_sys_epoll_wait + timeout param; exec.h + linuxabi 232/281 + test mock updated)
- [x] DEEPER root cause pinned: assert STILL fires -- libuv blocks on a background-thread eventfd, but our DEFERRED cooperative clone threads don't run while main blocks in epoll -> fd never fires -> 8s cap. Concurrent thread scheduling = next rung
- [x] run_tests 5399/0 incl test_linuxabi; boot_smoke PASS
- [x] Regression: qpoll (epoll TCP) OK, node --version still v22.22.2, busybox OK
- [x] docs/node_plan.md: Node->event loop + concurrency-gap next rung
- [x] changelog + arch-map + memory + version bump 3.33.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
