# Checklist — Real libxcb / X11 client bring-up (v3.194.0)

Goal: run REAL libxcb on Amni-Core toward a real X11 client (no theater). Node-arc loop.

- [x] Fetch real Debian libxcb.so.1 + libXau.so.6 + libXdmcp.so.6 (bookworm, .xz via llvm-ar), vendor into programs/rootfs/lib/x86_64-linux-gnu/
- [x] Backup efi_syscalls.c, linuxabi.c -> backups/*.v3.193/4 .bak
- [x] Guardian council (docs/guardian_councils/guardian_council_libxcb_x11.md)
- [x] xcbprobe.c: glibc-dynamic, links real libxcb, calls xcb_connect — build.sh + build_all.sh (stage libxcb libs)
- [x] VERIFY xcbprobe: ld-linux resolves the 4-deep graph; real libxcb runs -> "xcbprobe-17 libxcb-LOADED-and-RAN connect-result=err", code 0 (only ENOSYS=334 rseq, non-fatal)
- [x] CONFIRM glibc pthreads work post-v3.192 (glibcthread-17 ... ok) — required since libxcb harness is glibc
- [x] Kernel: FK_UNIX read/recv returns -EAGAIN on empty (was 0=EOF) so a live socket says try-again
- [x] Kernel: recvmsg(47)/sendmsg(46) handle FK_UNIX + iterate ALL iovecs (scatter/gather)
- [x] Kernel: named-socket abstract namespace (leading-NUL sun_path) normalized to pathname key
- [x] xcbhand.c: pthread X11 server (valid setup-success reply) + real libxcb client
- [x] VERIFY xcbhand: real libxcb xcb_connect_to_fd reaches xcb_connection_has_error=0 (X11 setup transport works end-to-end)
- [~] xcb_connect (full wrapper): libxcb parses roots_len=0 -> a setup-buffer read-alignment detail inside libxcb (kernel delivers contiguous bytes correctly; raw read has no hole). DOCUMENTED WIP — next rung needs libxcb-source-level trace of read_setup.
- [x] REGRESSION: boot_smoke PASS; sockpairtest/unixsock/unixsockc ok; glibcthread ok
- [x] changelog + master checklist updated; commit + push v3.194.0
