# Checklist — v3.38.0 NODE RUNS JS (cooperative thread scheduler)

- [x] Backups → `backups/{linuxabi,efi_main,efi_syscalls.h,test_linuxabi}.{c,h}.v3.38.0.bak`
- [x] Review (the maintainer): found v3.34 instrumentation blindness (clone(56) short-circuited pre-trace → "clone=0" was an artifact)
- [x] Probe: `C<tid>` at clone_record + `P<count>R<rip>` at epoll dispatch → C<2> + P<1> = hidden parked thread CONFIRMED
- [x] Pump hook: `amni_efi_syscalls_set_pump` (fn-ptr, no link dep) called in `efi_sys_epoll_wait` budget loop; wired in efi_main
- [x] Cooperative scheduler in linuxabi.c: per-thread park state (jmpbuf+rip/rsp/flags/FS), `lx_run_one` (fresh-start or longjmp-resume, value 1=exit/2=park), `lx_park` (save ctx → longjmp to spawner; restore globals on resume), park-on-futex-WAIT (in-thread), park-on-epoll-block (poll→park loop in dispatch 232/281, positive-timeout capped), round-robin fair scan (parked OR unstarted — parked-first starved fresh threads), LX_NTH 8→16
- [x] Exec-readiness: stat/lstat report 0755 exec bits (0x81ED/0x41ED — PATH search needs them), faccessat(269), execve(59) dispatch → g_lx_execve hook (callback wiring scoped next iter)
- [x] VERIFY: `node /thello.js` → `amni-sync:17` + `amni-node-js:17` + **exit 0**; 6 threads scheduled; io_uring ENOSYS→epoll fallback
- [x] test_linuxabi stat pin updated 0x8000→0x81ED (intentional behavior change, documented)
- [x] `run_tests.sh` → ALL GREEN (5399/0 + host KATs incl updated test_linuxabi)
- [x] `boot_smoke.ps1` PASS (autorun 4/4)
- [x] No regression: node --version (v22.22.2), qdyn (muslthread+dynhello on the rewritten clone/futex path), busybox sh + ls, qpoll (EPOLLIN both sockets 1292B)
- [x] changelog + node_plan + arch-map + memory + USB (692736 B) + commit/push
- Radar leftovers (non-fatal, next iter): gettid(186), statx(332), mremap(25), clock_getres(229), membarrier(324)
