# Guardian Council — v3.40.0: execve (shell externals) + Node HTTP over our TCP

## The two rungs
1. **execve**: `sh` could find externals (exec-bit stat from v3.38) but execve(59) had no loader. 2. **Node networking**: the last big runtime muscle before staging Claude Code.

## Guardians
- **Architect:** execve = image replacement, NOT process spawn: the callback loads the new ELF (+interp) via the same loader path as the `linux` cmd and jumps via new `amni_linux_exec` (fresh argv/env/auxv stack on the new image's stack; MSRs already set by the enclosing `amni_linux_run`; NEVER returns on success; child exit longjmps to the same `g_lx_jmp`) — exactly correct semantics for sh tail-exec. In-thread exec refused (-EACCES) honestly.
- **Sentinel:** PATH/PWD/SHELL env updated (/bin:/usr/bin first) — regression-check busybox sh. `getsockopt` previously returned 0 WITHOUT writing optval — libuv reads SO_ERROR from it (garbage = failed connect); now zeroes optval + sets optlen. getsockname/getpeername return AF_INET+zeros (minimal, honest). test_linuxabi unaffected (no pins on these).
- **Scholar:** libuv's async connect: connect → wait EPOLLOUT → `getsockopt(SO_ERROR)`==0 → connected. Our synchronous connect returns 0; sockets always report writable (tcp_poll&4) → EPOLLOUT fires (the v3.34 EPOLLOUT rung pays off here); SO_ERROR=0 completes it. dns.lookup runs on the uv threadpool — the v3.38 scheduler runs those workers (visible: q<1>..q<5> resumes + new clones during the fetch).
- **Engineer:** New `scripts/qnodenet.ps1` (qpoll pattern: host python http.server + dhcp + run thello_net.js, saves build/nodenet_serial.txt). Flagship thello.js untouched; thello_net.js staged separately.
- **Pathfinder:** With fs+timers+threads+HTTP all verified, the runtime substrate for Claude Code is essentially complete. Next: shutdown(48) (new radar entry, non-fatal), then https (Node's OpenSSL over these sockets), then stage the Claude Code npm tarball.

## Verdict (5–0)
Ship both. VERIFIED: `sh -c '/bin/busybox uname'` → execve → "Linux" + exit 0, ENOSYS none; `node /thello_net.js` → **http-status=200 body-len=1135** + exit 0 over the from-scratch TCP (radar adds only shutdown(48), non-fatal).
