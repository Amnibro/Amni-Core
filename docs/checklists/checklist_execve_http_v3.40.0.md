# Checklist — v3.40.0 execve + Node HTTP

- [x] Backups → `backups/{linuxabi.c,efi_main.c,fetch_node.sh}.v3.40.0.bak`
- [x] getsockopt(55) writes optval=0 (SO_ERROR for libuv async-connect) + optlen; getsockname(51)/getpeername(52) AF_INET minimal; setsockopt(54) split
- [x] `amni_linux_exec` (linuxabi.c): image-replacement jump (fresh argv/env/auxv stack on the new image; never returns; exit → same g_lx_jmp)
- [x] execve(59): in-thread refused (-13), `E<path>` trace; `lx_execve_cb` in efi_main (loads ELF+interp via the linux-cmd loader path); registered via `amni_linux_set_execve`
- [x] PATH=/bin:/usr/bin:/EFI/amni/programs (+PWD=/ SHELL=/bin/busybox) in run+exec env
- [x] thello_net.js staged (http.get to 10.0.2.2:8099) + new `scripts/qnodenet.ps1` (dhcp + host python server)
- [x] VERIFY execve: `sh -c '/bin/busybox uname'` → "Linux" + exit 0, ENOSYS none
- [x] VERIFY Node HTTP: **http-status=200 body-len=1135** + exit 0 over the from-scratch TCP; threadpool workers ran dns.lookup via the v3.38 scheduler
- [x] run_tests ALL GREEN; boot_smoke PASS
- [x] Regression battery ALL GREEN: FLAGSHIP all-four + exit 0, node --version, qdyn muslthread, busybox sh + ls, qpoll
- [x] changelog + node_plan + arch-map + memory + USB (695808 B) + commit/push
- Radar new: shutdown(48) non-fatal → next iter; then https.get (Node OpenSSL over our sockets) → stage Claude Code tarball
