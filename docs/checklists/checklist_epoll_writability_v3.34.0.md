# Checklist — v3.34.0 epoll EPOLLOUT/writability

- [x] Backup `src/kernel/efi_syscalls.c` + `linuxabi.c` → `backups/*.v3.34.0.bak`
- [x] Add `efi_fd_writable(int fd)` helper (stdout/stderr=1, sockets via tcp_poll&4, pipe-w if room, file/eventfd/timerfd=1, stdin/pipe-r/closed=0)
- [x] Rewrite `efi_epoll_scan` to honor `in[j].events`: report EPOLLIN when readable (unchanged), add EPOLLOUT when `(events&4) && writable`; emit the OR'd mask
- [x] Add gated (g_trc) diagnostics: `[epblk ep# to=# fd#:ev#:k#]` watched-set, `[w]/[r]` write/read fd+len, `[pipe]/[efd]/[epcreate]` fd alloc, `S<sig><handler>` sigaction, `K<tid><sig>` tkill (200/234→0)
- [x] `bash scripts/build_all.sh` (kernel + programs + assemble)
- [x] `bash scripts/fetch_node.sh` (re-stage node + thello.js; build_all wipes efi_boot)
- [x] `bash scripts/run_tests.sh` → **5399 passed, 0 failed** (incl test_linuxabi)
- [x] `powershell -File scripts/boot_smoke.ps1` PASS (autorun 4/4)
- [x] VERIFY: `qnode -Cmd "/usr/bin/node /thello.js"` → reaches uv__io_poll; **re-diagnosed** (NOT threading — single-threaded; ref'd-handle keeps loop alive). Script does not print yet — reported honestly; next probe scoped in node_plan.
- [x] No regression: node --version (v22.22.2), qbusybox, qdyn (dynhello+muslthread), qpoll (EPOLLIN both sockets 1292B)
- [x] Reverted 2 zero-effect speculative changes (stdio-as-regular-file, epoll force-wake hack) — evidence-based ABI only
- [x] changelog.md (Version 3.34.0) + docs/node_plan.md + architecture-map.md + memory
- [x] Refresh USB D: (copy build/efi_boot/EFI/BOOT/BOOTX64.EFI → /d/EFI/BOOT/)
- [x] Commit (-F build/commitmsg.txt) + push origin/master (no node binaries)
