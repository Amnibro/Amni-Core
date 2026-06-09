# Guardian Council — v3.32.0 STOCK NODE RUNS (node --version -> v22.22.2)

**Task:** crack Node's PlatformInit `(s.flags) != (-1)` assertion -> push Node to print its version. boot_smoke green; suite >=5399; no regression.

## Architect
The syscall trace showed `fcntl`(72) right before the assertion. node::PlatformInit checks the stdio fds: `s.flags = fcntl(fd, F_GETFL); CHECK_NE(s.flags, -1)`. Our efi_sys_fcntl returned `-9`(EBADF) for fd<3 -> musl returns -1 -> assertion fails. Fix: F_GETFL returns a valid mode (O_RDWR=2, |O_NONBLOCK for nonblock sockets) for ANY fd incl 0/1/2; F_SETFL nonblock path preserved. One-line, surgical. **Approve.**

## Sentinel
Honest + verified: after the fix, `node --version` printed **v22.22.2** and exited 0, ENOSYS none, no fault. Real stock Alpine Node 22.22.2, unmodified. (It tried to open ICU's icudt74l.dat -> ENOENT and continued -- --version needs no ICU data; noted, not hidden.) No regression: busybox, dynhello, qpoll (TCP nonblock via F_SETFL still works), suite 5399/0, boot green. **Approve.**

## Scholar
fcntl F_GETFL(3) returns the file status flags; on error -> -1. stdio fds (0/1/2) must report valid flags. Returning O_RDWR(2) satisfies Node's CHECK_NE(.,-1); O_NONBLOCK(0x800) OR'd for nonblock sockets keeps libuv correct. F_SETFL(4) unchanged (socket nonblock via tcp_setnb). **Approve.**

## Engineer
efi_syscalls.c efi_sys_fcntl: allow fd 0/1/2; F_GETFL -> 2(|0x800 for nonblock sock); F_SETFL preserved. Verified via qnode (v22.22.2) + qpoll/qbusybox/qdyn regressions + suite + boot_smoke. **Approve.**

## Pathfinder
THIS IS THE TARGET RUNG: a real, unmodified, stock Node.js binary executes end-to-end on Amni-Core's from-scratch Linux personality. Claude Code is a Node app -- the runtime it needs now runs. The remaining work is exercising more of Node (eval JS, fs, net) toward running Claude Code itself. **Approve.**

## Verdict
**5/5 APPROVE.** fcntl(F_GETFL) returns valid flags for stdio -> Node's PlatformInit passes -> `node --version` = v22.22.2, exit 0. Stock Node runs on Amni-Core. boot_smoke green; suite 5399/0; no regression.
