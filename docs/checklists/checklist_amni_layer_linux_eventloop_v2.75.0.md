# Checklist — Amni-Layer/Linux: event-loop primitives (eventfd/pipe/epoll) v2.75.0

- [x] Guardian council + backups (*.v2.75.0.bak)
- [x] exec.h: amni_kernel_api_t += sys_eventfd/sys_pipe/sys_epoll (appended, ABI-safe)
- [x] efi_syscalls.c: fd slot += kind(FK_FILE/EVENTFD/PIPE_R/PIPE_W/EPOLL)/evcount/pipe_idx; g_pipes[8]
      4KB-buffer table; efi_fd_alloc; efi_sys_eventfd (counter), efi_sys_pipe (2 fds + shared buffer),
      efi_sys_epoll (marker fd)
- [x] efi_sys_write: EVENTFD (counter+=val), PIPE_W (append to pipe buf), then file/console
- [x] efi_sys_read: EVENTFD (return counter + reset 0), PIPE_R (drain pipe buf), then file
- [x] efi_sys_close: pipe refcount (free pipe obj when both ends closed); clears kind/evcount/pipe_idx;
      efi_sys_open sets kind=FK_FILE (slot reuse safety)
- [x] linuxabi.c dispatch: eventfd2(290)/pipe2(293)+pipe(22)/epoll_create1(291)+epoll_create(213) ->
      api hooks; epoll_ctl(233)->0; epoll_wait(232)/epoll_pwait(281)->0 (honest: no async readiness yet)
- [x] programs/musleventfd.c (eventfd write17/read17 + pipe write/read round-trip); build.sh + build_all
- [x] test_linuxabi.c: eventfd2/pipe2/epoll_create1/epoll_ctl/epoll_wait routing -- now 38/38
- [x] host-verify test_linuxabi (38/38)
- [x] build_all OK (BOOTX64.EFI 572928 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux musleventfd` -> eventfd wrote 17/read 17 OK, pipe round-trip 24 bytes
      'Rao! through a real pipe', ALL OK exit 0 (build/musleventfd.png)
- [x] changelog + architecture-map; engineering build v2.75.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + musleventfd)
- [ ] NEXT: epoll readiness (epoll_wait returns ready for a written eventfd/pipe so a real libuv loop
      progresses) + a tiny epoll-loop fixture -> Node's event loop; HONEST gap: epoll_wait currently 0
