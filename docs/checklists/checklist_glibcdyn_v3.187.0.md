# Checklist — v3.187.0: glibc dynamic linking (a real glibc-dynamic binary runs)

- [x] Scan: #1 unlock for real GUI binaries (browsers/Electron/Chromium = glibc-dynamic) = glibc dynamic linking; loader has the machinery (runs musl/node), v3.186 blocked on SOURCING glibc
- [x] Tools check: ar NO but 7z+xz+tar+curl YES (7z opens .deb + .tar)
- [x] SOURCED glibc on the host: curl deb.debian.org pool -> libc6_2.43-2_amd64.deb + coreutils_9.7-3_amd64.deb; 7z+tar extract -> ld-linux-x86-64.so.2 (230KB) + libc.so.6 (2MB) + /usr/bin/echo (glibc-dynamic PIE: interp /lib64/ld-linux-x86-64.so.2, NEEDED libc.so.6)
- [x] Guardian council (docs/guardian_councils/guardian_council_glibcdyn_v3.187.md) — unanimous: staging-only, zero kernel risk
- [x] NO kernel edit (loader already has the interp/AT_BASE machinery) -> kernel byte-identical to v3.186; node (musl) unaffected
- [x] VENDORED (gitignored): programs/rootfs/lib64/ld-linux-x86-64.so.2 + programs/rootfs/lib/x86_64-linux-gnu/libc.so.6 + programs/rootfs/bin/gecho; .gitignore updated
- [x] STAGED via build_all.sh: guest /lib64/ld-linux-x86-64.so.2 + /lib/x86_64-linux-gnu/libc.so.6 (+ mirrors at /lib64/libc.so.6 + /lib/x86_64-linux-gnu/ld-linux for ld.so search) + /gecho
- [x] qglibc.ps1 runs `/gecho amni-glibc-42`, checks amni-glibc-42 + entering ld.so
- [x] Build: build_all (stages glibc) + fetch_node (kernel byte-identical to v3.186)
- [x] VERIFIED `linux /gecho amni-glibc-42`: loader -> `DYNAMIC ELF, interp=/lib64/ld-linux-x86-64.so.2` -> loads ld.so at base -> glibc ld-linux relocates + mmaps libc.so.6 + glibc startup (TLS/arch_prctl/set_tid_address) -> echo prints `amni-glibc-42` -> exit 0 (only ENOSYS = 334 rseq, optional, glibc falls back) -> glibc-dynamic-binary-runs=True
- [x] NO regression (NO kernel change): qglibc True + qnode True/True + qguirender guirender-17 all green; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.186.0 -> 3.187.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = echo is the first/tiny glibc binary; bigger glibc GUI binaries need more of the glibc syscall surface, closed as they surface; rseq benign) + pushed origin/master
- [x] memory file updated
