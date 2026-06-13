# Guardian Council — v3.187.0: glibc dynamic linking (a real glibc-dynamic binary runs)

Question: the #1 general unlock for real GUI binaries (browsers/Electron/Chromium are glibc-dynamic) is glibc dynamic linking. v3.186 had the loader machinery but no glibc binaries. Source them + run one.

## Architect
The loader (amni_elf_load) already loads an ELF's PT_INTERP, sets AT_BASE, and jumps to the interpreter — that's how musl-dynamic node runs. glibc is the same mechanism with a different interpreter (ld-linux-x86-64.so.2) + libc (libc.so.6). So the move is pure STAGING: source the glibc runtime + a tiny glibc-dynamic binary, place them at the guest paths the binary expects, and run it. No new loader machinery. Vote: source + stage + run, no kernel edit expected.

## Sentinel
ZERO kernel change — we downloaded Debian's libc6 (2.43-2) + coreutils (9.7-3) .debs on the host, extracted ld-linux-x86-64.so.2 + libc.so.6 + /usr/bin/echo (a glibc-dynamic PIE: interp /lib64/ld-linux-x86-64.so.2, NEEDED libc.so.6), vendored them into programs/rootfs (gitignored), and staged them via build_all.sh to the guest /lib64, /lib/x86_64-linux-gnu, /lib64 (mirror), and /gecho. The kernel is byte-identical to v3.186; node (musl) is unaffected. The glibc binaries are gitignored (never committed). Vote: YES, staging-only, zero kernel risk.

## Scholar
Verify host-side: `linux /gecho amni-glibc-42` → the loader reports `DYNAMIC ELF, interp=/lib64/ld-linux-x86-64.so.2`, loads ld.so at a base, enters it; glibc's ld-linux relocates itself, openat/mmap's libc.so.6, runs glibc's startup (TLS via arch_prctl, set_tid_address, etc.), and echo prints `amni-glibc-42` → exit 0. The ONLY ENOSYS hit was 334 (rseq) — optional, glibc falls back, echo completes. `glibc-dynamic-binary-runs=True`. This proves glibc's dynamic linker + libc + a real glibc binary work end-to-end. Vote: glibc binary prints its arg + exit 0 = the proof.

## Engineer
Sourced via curl (deb.debian.org pool) + 7z/tar extraction. Vendored: programs/rootfs/lib64/ld-linux-x86-64.so.2, programs/rootfs/lib/x86_64-linux-gnu/libc.so.6, programs/rootfs/bin/gecho. build_all.sh stages them to the ESP. qglibc.ps1 runs `/gecho amni-glibc-42`. No .c edit. rseq(334) is a benign ENOSYS (glibc handles it); future bigger glibc binaries will surface more startup syscalls — close them as they appear (the node-arc pattern). Vote: stage + run, gitignore the binaries.

## Pathfinder
This is THE door. Real browsers, Electron (and thus Claude Desktop's renderer), Chromium, Steam, and virtually all stock Linux GUI binaries are glibc-dynamic. Proving glibc's ld-linux + libc.so.6 + a real glibc binary run on Amni-Core means the binary-compatibility layer now spans BOTH musl (node) AND glibc — the no-skipping-corners "ANY Linux binary" directive made real for the glibc half. Honest scope: a tiny coreutils binary (echo) is the first; bigger glibc binaries (GUI toolkits) will need more of the glibc syscall surface (each closed as it surfaces), but the dynamic-linking mechanism itself is PROVEN. Vote: ship glibcdyn-17.

## Verdict — UNANIMOUS
Ship `glibcdyn-17` (a real glibc-dynamic binary runs): sourced Debian's glibc runtime (ld-linux-x86-64.so.2 + libc.so.6) + a glibc-dynamic coreutils echo, staged them, and ran `linux /gecho amni-glibc-42` → the loader loaded glibc's ld.so, it mmap'd libc.so.6, glibc startup completed, echo printed `amni-glibc-42`, exit 0 (only the optional rseq(334) was a benign ENOSYS fallback). ZERO kernel change — staging-only; node (musl) byte-identical. The binary-compat layer now spans musl AND glibc — the door to real GUI binaries (browsers/Electron/Chromium). Honest scope: bigger glibc GUI binaries will need more of the glibc syscall surface, closed as they surface. Re-verify qnode/qguirender + qreg ALL-REG-PASS.
