# Checklist — Amni-Layer/Linux: epoll readiness (libuv loop step) v2.77.0

- [x] Guardian council + backups (*.v2.77.0.bak)
- [x] exec.h: api += sys_epoll_ctl(epfd,op,fd,events,data)/sys_epoll_wait(epfd,out,maxevents)
- [x] efi_syscalls.c: g_epolls[4] interest table (16 entries each); efi_fd_readable (eventfd evcount>0 /
      pipe wpos>rpos / file always); efi_sys_epoll allocs an epoll slot + links via fd.pipe_idx;
      efi_sys_epoll_ctl (ADD/MOD/DEL records {fd,events,data}); efi_sys_epoll_wait (scan interest,
      emit packed epoll_event {EPOLLIN, data} for each readable fd, return count); close frees the slot
- [x] linuxabi.c dispatch: epoll_ctl(233) reads packed epoll_event (u32 events @0, u64 data @4) ->
      sys_epoll_ctl; epoll_wait(232)/epoll_pwait(281) -> sys_epoll_wait
- [x] programs/muslepoll.c (epoll_create1 + eventfd + epoll_ctl ADD + write eventfd + epoll_wait ->
      ready fd + read eventfd); build.sh + build_all stage it
- [x] test_linuxabi.c: epoll_ctl parses events/data + routes; epoll_wait returns count + emits
      epoll_event -- now 39/39
- [x] host-verify test_linuxabi (39/39)
- [x] build_all OK (BOOTX64.EFI 574976 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE (MILESTONE): `linux muslepoll` -> epoll_wait reported 1 ready fd, data=0x1717,
      eventfd value read=1, epoll readiness ALL OK, exit 0 (build/muslepoll.png)
- [x] changelog + architecture-map; engineering build v2.77.0 (skip 2.76; on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + muslepoll)
- [ ] NEXT: level vs edge-trigger nuance + epoll on a pipe; OR obtain a small real static-musl Node-ish
      program / try to build a tiny libuv-using binary to map the remaining Node gap
