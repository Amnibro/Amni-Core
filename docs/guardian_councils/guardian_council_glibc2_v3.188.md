# Guardian Council — v3.188.0: richer glibc binaries (cat + ls, multi-library)

Question: v3.187 ran a tiny glibc echo. Widen + harden the glibc surface toward the heavy GUI binaries by running richer real glibc binaries (file I/O, directory listing, multiple shared libraries).

## Architect
The heavy GUI binaries (browsers/Electron/Chromium) link dozens of shared libraries and exercise a broad syscall surface. The way to harden toward them is to run progressively richer REAL glibc binaries and confirm the dynamic linker + syscall surface hold. coreutils `cat` (openat/fstat/read/write) and `ls` (getdents64 + 4 shared libs: libc + libcap + libselinux + libpcre2) are the natural next steps. Vote: source + run cat + ls.

## Sentinel
ZERO kernel change — both binaries run on the existing syscall surface. cat read /etc/resolv.conf and printed it (exit 0); ls loaded FOUR shared libraries (multi-library dynamic linking) and listed /etc (exit 0). The ENOSYS hits — 334 (rseq), 221 (fadvise64), 326 (copy_file_range), 137 (statfs) — are all OPTIONAL: glibc/coreutils probe them and fall back, the binaries complete correctly. We did NOT implement them (cat/ls work without; implementing a failure-signal syscall to succeed is the v3.181 trap). kernel byte-identical to v3.187; node/musl unaffected. Glibc libs are gitignored. Vote: YES, zero kernel risk, optional-ENOSYS left as fallbacks.

## Scholar
Verify host-side: `linux /gcat /etc/resolv.conf` → glibc cat opens + reads + writes the file → prints `nameserver 10.0.2.3` → exit 0 (glibc file I/O proven). `linux /gls /etc` → glibc ls loads libc + libcap + libselinux + libpcre2, getdents64's the dir, formats columns → `amni_env  ca.pem  hosts  ld-musl-x86_64.path  resolv.conf` → exit 0 (multi-library dynamic linking + directory listing proven). Three glibc binaries now run (echo, cat, ls). Vote: both binaries' correct output + exit 0 = the proof.

## Engineer
Reused the v3.187 glibc source recipe: cat/ls came from the already-extracted coreutils deb; ls's 3 extra libs (libcap.so.2, libselinux.so.1, libpcre2-8.so.0) sourced from Debian (libcap2/libselinux1/pcre2 debs via curl + 7z/tar). Vendored into programs/rootfs (gitignored), staged by build_all.sh to the guest /lib/x86_64-linux-gnu + /gcat + /gls. qgcat.ps1 + qgls.ps1 verify. No .c edit. Vote: source + stage + run, gitignore the binaries.

## Pathfinder
Multi-library dynamic linking is the real test — the GUI binaries we want (Electron, a browser) load many .so files, and ls proved our ld-linux resolves + relocates + runs a 4-library glibc binary correctly. Combined with cat's file I/O, the glibc compat now handles real-world coreutils. Honest scope: these are coreutils, not GUI binaries yet; the remaining climb is bigger glibc binaries (threaded, GUI toolkits) surfacing more syscalls (each closed as it appears) + a glibc graphics binary that renders. But the glibc surface is materially wider + proven on multi-lib binaries. Vote: ship glibc2-17.

## Verdict — UNANIMOUS
Ship `glibc2-17` (richer glibc binaries run): glibc `cat` reads + prints a file (file I/O), and glibc `ls` loads four shared libraries (libc + libcap + libselinux + libpcre2) and lists a directory via getdents64 — both exit 0. Three glibc binaries now run (echo/cat/ls), including multi-library dynamic linking — exactly what the heavy GUI binaries need. ZERO kernel change (the optional ENOSYS — rseq/fadvise64/copy_file_range/statfs — are glibc fallbacks, left as-is). Re-verify qglibc(gecho)/qgcat/qnode/qguirender + qreg ALL-REG-PASS.
