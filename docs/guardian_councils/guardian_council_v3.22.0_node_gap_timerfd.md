# Guardian Council — v3.22.0 Node-startup gap-probe + timerfd (Node arc rung 3 scoping + rung 4)

**Task:** (1) Gap-probe the syscall sequence real Node/libuv hits at startup (programs/linuxgap.c) and report which are MISSING (-ENOSYS/-38) vs OK. (2) Implement the missing libuv touchpoints — chiefly a real `timerfd_create`/`timerfd_settime` that `epoll_wait` can wait on (the cleanest demonstrable one), plus `signalfd4`/`prctl` no-ENOSYS. (3) Note honestly whether a static-musl Node binary is even obtainable; don't attempt the multi-hour V8 build in a loop iter — scope it. boot_smoke green; suite >=5399.

## Architect
Default dispatch returns -38 (ENOSYS); timerfd(283/286), signalfd4(289), prctl(157) hit it. timerfd is the right one to make REAL: a new `FK_TIMERFD` fd whose readiness is `rdtsc() >= expiry` — reuse `g_files[].evcount` as expiry-ns and `.size` as interval-ns, no struct growth. `efi_fd_readable` already drives epoll, so a timerfd that reports ready when expired makes `epoll_wait` fire on it — exactly libuv's timer-via-epoll shape. signalfd4 → a never-firing eventfd-like fd (no signals in our model) so Node's signal setup doesn't ENOSYS; prctl → 0. **Approve.**

## Sentinel
Honest probe: linuxgap calls each syscall and prints the raw return + MISSING/OK classification — no faking. The timerfd is REAL (rdtsc-clocked elapsed time, fires once armed), verified by epoll actually reporting it ready + read() returning expirations=1. signalfd as a non-firing placeholder is disclosed as such in changelog/plan, not dressed up as full signal delivery. **Approve.**

## Scholar
x86-64 nums: timerfd_create=283(clockid,flags), timerfd_settime=286(fd,flags,new*,old*), signalfd4=289, prctl=157. itimerspec = 4×u64 {it_interval.sec,.nsec, it_value.sec,.nsec}; arm expiry=now+value, disarm if value==0; one-shot clears, interval rearms. timerfd read yields u64 expiration count. rdtsc treated as ns (consistent with existing clock_gettime case 228). **Approve.**

## Engineer
exec.h += sys_timerfd_create/settime; efi_syscalls.c += FK_TIMERFD, create/settime, read+readable branches, api hooks; linuxabi 283/286 -> hooks, 289 -> eventfd placeholder, 157 -> 0. New raw-syscall linuxgap.c (sc1/3/4/6) + programs/build.sh + build_all.sh staging + scripts/qgap.ps1 (qjit-style, no net). suite incl test_linuxabi must stay green. **Approve.**

## Pathfinder
A timer fd that epoll waits on is a core libuv loop primitive; landing it (and clearing the ENOSYS on signalfd/prctl) removes concrete blockers and the gap-probe gives the exact ranked next-syscall list for real Node. Static-musl Node honestly scoped, not faked. **Approve.**

## Verdict
**5/5 APPROVE.** Gap-probe + real timerfd (epoll-waitable) + signalfd4/prctl no-ENOSYS; verify timerfd FIRES via epoll live. Report honestly; scope the V8/static-musl build. boot_smoke green; suite >=5399.
