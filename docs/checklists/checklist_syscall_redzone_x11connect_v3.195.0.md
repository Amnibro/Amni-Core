# Checklist — Syscall red-zone fix + real libxcb X11 connection (v3.195.0)

Goal: real libxcb completes the X11 connection handshake (was WIP roots_len=0 in v3.194). Root cause = LSTAR clobbering the guest red zone.

- [x] Multi-agent workflow: research libxcb read_setup, X11 request spec, kernel gaps, win32 audit -> sequenced plan
- [x] Fetch libxcb 1.15 source; confirm read_setup reads 8-byte generic header then length*4 into setup+8 (contiguous)
- [x] Isolate: pure-kernel raw-read repro (xcbraw, no libxcb) reproduces the [8..31] hole; garbage = saved registers
- [x] Root cause: LSTAR saves callee-saved regs into the guest 128-byte red zone [rsp-64..-24]; static buffer makes it pass
- [x] Backup linuxabi.c -> backups/linuxabi.c.v3.195.0.bak
- [x] Guardian council (docs/guardian_councils/guardian_council_syscall_redzone.md)
- [x] Fix LSTAR entry (linuxabi.c): save regs at [rsp-136..-176] (below red zone), C-frame subq $192, restore from same offsets
- [x] Fix coupled cow2 fork-launch restore (line 241): same [-136..-176] offsets
- [x] Build clean (EXIT=0)
- [x] VERIFY xcbhand: real libxcb -> roots_len=1, "xchand-17 real-libxcb-completed-X11-handshake-with-our-server"
- [x] VERIFY xcbraw (stack buffers): "xcbraw-17 raw-read-delivered-setup-intact", roots_len=1
- [x] Add xcbraw to build.sh + build_all.sh as a permanent red-zone regression
- [x] REGRESSION: boot_smoke PASS; forkcow3b (cow2 fork) pass; muslthreads/glibcthread/muslthread ok; unixsock ok
- [x] changelog + master checklist updated; commit + push v3.195.0
