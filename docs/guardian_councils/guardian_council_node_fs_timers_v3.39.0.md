# Guardian Council — v3.39.0: Node fs + timers verified; syscall radar cleaned

## The question
With JS executing end-to-end (v3.38), what proves the runtime is *useful* for Claude Code next? The radar showed 5 leftover gaps; Node depth (fs, timers) was unexercised.

## Guardians
- **Architect:** Implement the radar five faithfully — gettid from the real scheduler state (main=1, else pend tid via g_lx_cur_idx), statx translated at its own buffer layout (mask/blksize/nlink/mode@28/ino@40/size@48), mremap as alloc+copy (MAYMOVE semantics), clock_getres 1ms, membarrier 0. No stubs that lie.
- **Sentinel:** statx shares the open/fsize/finode path with newfstatat (consistent inodes); mremap returns -ENOMEM properly on alloc failure; gettid never reads pend with an invalid idx (guards on g_lx_clone_cur). Flagship `node /thello.js` must keep BOTH original outputs while gaining fs+timer ones.
- **Scholar:** statx(332) args = dirfd,path,flags,mask,buf — empty-path flag 0x1000 means use dirfd. io_uring_setup(425) staying ENOSYS is *correct* (Node's probe → epoll fallback by design) — the radar's one remaining entry is intentional, not a gap.
- **Engineer:** thello.js upgraded to exercise fs.writeFileSync→readFileSync roundtrip (the EFI-FS write-flush-on-close + re-open-read path) and setTimeout(50ms) (libuv timer → epoll timeout → loop wake → callback). Both are leveraged checks of deep machinery.
- **Pathfinder:** fs + timers are exactly what Claude Code leans on (config files, fs walks, scheduling). Next: net/http over our sockets (needs DHCP in the qnode run), execve callback for shell externals.

## Verdict (5–0)
Ship the five syscalls + the upgraded flagship test. VERIFIED: `amni-sync:17`, `amni-fs:fs-roundtrip-17`, `amni-node-js:17`, `amni-timer:17`, exit 0; radar = io_uring only (intentional).
