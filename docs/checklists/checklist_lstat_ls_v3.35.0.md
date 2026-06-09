# Checklist — v3.35.0 stock `ls` (lstat) + Node loop handle-hunt

- [x] Backups → `backups/{linuxabi,efi_syscalls}.c.v3.35.0.bak`
- [x] Add lifecycle diagnostics: `efi_sys_close`→`[clFD]`, `efi_sys_epoll_ctl`→`[epctl ep# op# fd# ev#]`
- [x] Node handle-hunt: traced lifecycle → script NEVER reached (thello.js/package.json never opened); active loop epoll9 (signal-pipe fd10 + wq_async fd12, both non-handle-counting); epoll3 abandoned → alive-keeper is a no-fd ref'd handle. Scoped to v3.37.0.
- [x] Broadening: `busybox ls /lib` → getdents64 already works; **lstat(6) was the gap** (ENOSYS 6)
- [x] Implement lstat: `case 6` shares `case 4` (stat) + set st_dev/st_ino
- [x] `bash scripts/build_all.sh` + `bash scripts/fetch_node.sh`
- [x] VERIFY: `qbusybox -Cmd "/bin/busybox ls /lib"` → clean multi-column listing of 20 libs, exit 0, ENOSYS none
- [x] `bash scripts/run_tests.sh` → 5399 passed, 0 failed
- [x] `boot_smoke.ps1` PASS (autorun 4/4)
- [x] No regression: node --version (v22.22.2), busybox echo, dynhello+muslthread, qpoll (EPOLLIN both sockets 1292B)
- [x] changelog + node_plan + arch-map + memory + USB refresh + commit/push
