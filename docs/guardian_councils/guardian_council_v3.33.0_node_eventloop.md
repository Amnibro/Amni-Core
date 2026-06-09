# Guardian Council — v3.33.0 Node runs JS into the libuv event loop; pin the concurrency gap

**Task:** exercise Node beyond --version (run JS / a .js file). Report how far; fix what's quick. boot_smoke green; suite >=5399; no regression.

## Architect
`node -e <script>` failed only due to a serial dropped-space (arrived as `-e<script>`); a `.js` FILE is the right, representative test (it's what Claude Code is). `node /thello.js` drives V8 init + enters libuv's `uv__io_poll`, which asserts `timeout != -1` (epoll must block, not return 0, on an infinite timeout). Our `sys_epoll_wait` ignored the timeout. Fix: honor it -- block/pump (via efi_fd_readable, which pumps the net for socket fds) up to `timeout` ms; cap an infinite (-1) wait at 8s so it can't hard-hang. Correct + needed for libuv. **Approve.**

## Sentinel
Honest: the epoll fix is correct but did NOT make Node run the JS -- the assert still fires because the wait times out. ROOT CAUSE pinned: libuv blocks on an eventfd a background thread should signal, but our DEFERRED cooperative clone threads only run at futex/join points, never while the main thread blocks in epoll -> the fd never fires -> 8s cap -> assert. This is the cooperative-threading limitation; real concurrent thread scheduling is the next (substantial) rung -- scoped, not faked. node --version + qpoll + busybox + suite all still pass. **Approve.**

## Scholar
epoll_pwait(281)/epoll_wait(232): a3 = timeout (ms); -1 = infinite. libuv uv__io_poll(linux.c:1477) `assert(timeout != -1)` in the nfds==0 branch. Timeout threaded via the api (sys_epoll_wait gains an int timeout; test mock + linuxabi updated). Stall via bs->stall(us). **Approve.**

## Engineer
exec.h sys_epoll_wait += timeout; efi_syscalls.c efi_epoll_scan + blocking efi_sys_epoll_wait (bs->stall, 8s cap); linuxabi 232/281 pass a3; tests/test_linuxabi.c mock_epwait += timeout; fetch_node stages thello.js. suite 5399/0 incl test_linuxabi; boot + qpoll + qnode(--version) no regression. **Approve.**

## Pathfinder
Node now runs V8 + enters its event loop -- far past --version. The blocker is the real-threads gap (Node/V8/libuv use concurrent threads + eventfd/futex signaling). Implementing concurrent thread scheduling (the substrate has a scheduler; boot-services mode is cooperative today) is the path to Node running JS end-to-end -> Claude Code. Clear, named next rung. **Approve.**

## Verdict
**5/5 APPROVE.** Timeout-honoring epoll_wait (correct, non-regressing) + Node reaches the libuv event loop; root cause of the next gap = cooperative deferred-thread model can't signal a blocked main thread (concurrent threads = next rung). boot_smoke green; suite 5399/0.
