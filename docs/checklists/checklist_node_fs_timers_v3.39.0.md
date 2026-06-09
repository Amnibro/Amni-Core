# Checklist — v3.39.0 Node fs + timers + radar clean

- [x] Backups → `backups/{linuxabi.c,fetch_node.sh}.v3.39.0.bak`
- [x] gettid(186): real tid from scheduler (main=1, clone-thread = pend[g_lx_cur_idx].tid)
- [x] statx(332): full translation at statx layout (mask 0x7ff, blksize, nlink, mode@28 with exec bits, ino@40 via finode, size@48); empty-path→dirfd
- [x] mremap(25): grow = mmap new + copy (MAYMOVE); shrink/equal = return old
- [x] clock_getres(229): 1ms timespec; membarrier(324): 0
- [x] thello.js upgraded: fs.writeFileSync→readFileSync roundtrip + setTimeout(50ms)
- [x] VERIFY flagship: amni-sync:17 + amni-fs:fs-roundtrip-17 + amni-node-js:17 + amni-timer:17 + exit 0; radar shrunk 6→1 (io_uring 425 = intentional ENOSYS, Node falls back to epoll)
- [x] run_tests ALL GREEN; boot_smoke PASS (autorun 4/4)
- [x] No regression: node --version (v22.22.2), qdyn muslthread, busybox sh + ls, qpoll (EPOLLIN both sockets 1292B)
- [x] changelog + node_plan + arch-map + memory + USB (693760 B) + commit/push
- Scoped next (v3.40.0): Node net/http over our sockets (DHCP in qnode run), execve callback in efi_main → sh externals
