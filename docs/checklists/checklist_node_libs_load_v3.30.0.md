# Checklist — v3.30.0 Node's full lib closure loads + Node's own C++ runs

- [x] Guardian council (5/5) + backups *.v3.30.0.bak (exec.h, efi_syscalls.c, linuxabi.c, fetch_node.sh)
- [x] Instrument: gated trace (g_trc auto-on when a .so opens) in efi_sys_open (path+fd+sz) + efi_sys_mmap_fd (fd/len/off/fl/ret)
- [x] BUG1 /lib path: ld.so opens /lib/libX (ENOENT, libs were in /usr/lib) -> fetch_node.sh stages libs in /lib (+ /usr/lib) -> all 16 direct libs OPEN
- [x] BUG2 dedup: only libz mapped (1 fl=2), rest aliased -- fstat returned st_ino=0 for all -> musl (st_dev,st_ino) dedup collides. FIX: unique per-file inode (g_ino counter -> g_files[].evcount at read-open; exec.h sys_finode; efi_sys_finode; linuxabi fstat sets st_dev=1 + st_ino). Result: 18 libs mapped, 0 symbol-not-found, 0 load failures
- [x] BUG3 PlatformInit assert (s.flags != -1): rt_sigaction(13) left oldact untouched -> FIX: zero oldact (a2). Node past signal setup
- [x] EFI_NFD 16 -> 64 (fd headroom for real apps)
- [x] build_all + fetch_node + qnode each step; run_tests 5399/0; boot_smoke PASS; busybox + dynhello regression OK
- [x] RESULT (HONEST): Node loads its full 18-lib closure + resolves ALL symbols + runs its own C++ (node::PlatformInit) + deep V8/Node init -> now #UD (invalid opcode) at 0xA0000 (bad indirect jump in V8/Node init); node --version NOT printed yet
- [x] docs/node_plan.md: lib-load breakthrough + the 3 fixes + next gap (#UD at 0xA0000)
- [x] changelog + arch-map + memory + version bump 3.30.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master (fixes + tooling; NO node binaries)
