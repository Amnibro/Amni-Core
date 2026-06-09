# Guardian Council — v3.35.0: stock `ls` (lstat) + Node loop handle-hunt

## The two questions
1. **Node loop (carried frontier):** which ref'd libuv handle keeps Node's main loop alive so it blocks in `uv__io_poll` instead of running the script + exiting?
2. **Broadening (ANY-Linux-binary):** can a stock binary list a real directory? (npm / Claude Code install paths need `readdir`+`lstat`.)

## Evidence gathered this iteration
- **Node handle-hunt (lifecycle trace — new `[clFD]` close + `[epctl ep# op# fd# ev#]` traces):** Node closes fd3 repeatedly (lib loads), creates an *empty* epoll (epcreate3, never `epoll_ctl`'d → abandoned), then the active loop epcreate9 with ONLY two `epoll_ctl ADD`s: the signal-pipe read-end (fd10, EPOLLIN) + the wq_async eventfd (fd12, EPOLLIN). Both are **non-handle-counting** in libuv (the signal io-watcher + an unref'd async). **`thello.js` and `package.json` are NEVER opened** → Node blocks in *early bootstrap*, before the main module is even resolved. ⇒ the alive-keeper is a **handle with no epoll fd** (a ref'd `uv_signal`/`uv_async`/timer), and the deadlock has no work to progress — it cannot be unblocked from the syscall layer without knowing exactly which handle Node refs + why. Scoped honestly to v3.37.0 (study Node's bootstrap loop entry).
- **Broadening — DECISIVE WIN:** `busybox ls /lib` enumerated all 20 staged libs (so `getdents64` already works — `efi_sys_open` pre-formats `linux_dirent64` at open time), but every entry failed "Function not implemented" = **`lstat`(6) unimplemented** (ENOSYS radar: `6`). `lstat` == `stat` for our FS (no symlinks), and `stat`(4) already works.

## Guardians
- **Architect:** Wire `case 6` (lstat) to share `case 4` (stat) — minimal, faithful, no new surface. Also set `st_dev`/`st_ino` on stat/lstat (ls/tools dislike ino=0). The Node loop is a separate, deeper rung — don't force a guess from the syscall layer; instrument + scope.
- **Sentinel:** lstat sharing stat can't regress fstat(5)/newfstatat(262)/the musl ld.so dedup (those use fstat, unchanged). Adding st_ino to stat is cosmetic for existing users. Verify suite + node-load path + qpoll unaffected.
- **Scholar:** x86-64 syscall 6 = lstat(path, statbuf) — same ABI as stat(4). For a FS with no symlinks, lstat≡stat is correct. `ls` lstats each entry for type/mode; with S_IFREG returned it lists them as files.
- **Engineer:** One-line case-merge + a fresh stat enrichment. The lifecycle diagnostics ([clFD], [epctl]) are cheap, gated, and were the instrument that proved "script never reached" — keep them.
- **Pathfinder:** Shipping `ls` is a real, verifiable step toward "ANY Linux binary" that Claude Code's install needs, AND it advanced the Node diagnosis. A bigger move than forcing the (genuinely deep) Node loop fix prematurely.

## Verdict (5–0)
Implement `lstat`(6) via the shared stat case (+ st_dev/st_ino); keep the new lifecycle diagnostics; refine + honestly scope the Node loop frontier. Verify `busybox ls /lib` lists cleanly + no regression to node --version / qpoll / dynhello / busybox-echo / suite / boot_smoke.
