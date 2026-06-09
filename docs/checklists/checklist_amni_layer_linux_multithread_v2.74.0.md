# Checklist — Amni-Layer/Linux: multi-thread + mutex hardening v2.74.0

- [x] Guardian council (brief) + backups (build.sh, build_all.sh *.v2.74.0.bak)
- [x] programs/muslthreads.c: 3 real pthreads (pthread_create x3, each computes (i+1)*17), pthread_join
      all 3, a pthread_mutex around a shared counter; verifies per-thread results + counter
- [x] build.sh + build_all.sh build/stage muslthreads via zig
- [x] NO kernel change needed -- the v2.73 deferred-clone model scaled to 3 threads + mutex as-is
      (mutexes are trivially uncontended under cooperative one-at-a-time execution; joins are sequential
      so first-pending runs the right thread)
- [x] build_all OK (BOOTX64.EFI 571392 bytes, byte-identical to v2.73 -> suite 5399/0 + test_linuxabi
      34/34 carry over; kernel unchanged); boot_smoke PASS
- [x] VERIFY LIVE (MILESTONE): `linux muslthreads` -> thread 0=17, 1=34, 2=51, mutex counter=102
      (expect 102), 3 real pthreads + mutex ALL OK, exit 0 (build/muslthreads.png)
- [x] changelog + architecture-map; engineering build v2.74.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + muslthreads)
- [ ] NEXT: detached threads (pthread_detach -> __unmapself/munmap path) OR reach Node's event loop
      (epoll_create1 291/epoll_ctl 233/eventfd2 290/pipe2 293) -> map libuv needs
