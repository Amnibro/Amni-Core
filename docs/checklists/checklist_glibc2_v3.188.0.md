# Checklist — v3.188.0: richer glibc binaries (cat + ls, multi-library)

- [x] Scan: v3.187 ran a tiny glibc echo; widen+harden glibc toward heavy GUI binaries by running richer real glibc binaries (file I/O, dir listing, multi-lib)
- [x] Guardian council (docs/guardian_councils/guardian_council_glibc2_v3.188.md) — unanimous: source+run cat+ls, zero kernel risk
- [x] NO kernel edit (both run on the existing syscall surface) -> kernel byte-identical to v3.187; node/musl unaffected
- [x] cat: vendored programs/rootfs/bin/gcat (from the already-extracted coreutils deb; NEEDED libc.so.6 only); staged by build_all.sh; gitignored
- [x] ls: vendored programs/rootfs/bin/gls (NEEDED libc.so.6 + libcap.so.2 + libselinux.so.1) + sourced the 3 libs from Debian (libcap2_2.78-1 + libselinux1_3.8.1-1 + libpcre2-8-0_10.47-2 via curl + 7z/tar) into programs/rootfs/lib/x86_64-linux-gnu/; staged; gitignored
- [x] build_all.sh staging extended: gcat + gls + libcap.so.2/libselinux.so.1/libpcre2-8.so.0
- [x] qgcat.ps1 (`/gcat /etc/resolv.conf`) + qgls.ps1 (`/gls /etc`)
- [x] Build: build_all (stages glibc bins+libs) + fetch_node (kernel byte-identical to v3.187)
- [x] VERIFIED `linux /gcat /etc/resolv.conf`: glibc cat openat+fstat+read+write -> prints `nameserver 10.0.2.3` -> exit 0 (glibc file I/O); ENOSYS 334/221/326 = optional fallbacks (rseq/fadvise64/copy_file_range), cat completes
- [x] VERIFIED `linux /gls /etc`: glibc ls loads libc + libcap + libselinux + libpcre2 (4 shared libs, MULTI-LIBRARY dynamic linking) + getdents64 -> `amni_env  ca.pem  hosts  ld-musl-x86_64.path  resolv.conf` -> exit 0; ENOSYS 334/137 = optional (rseq/statfs), ls completes
- [x] NO regression (NO kernel change): qglibc(gecho) + qgcat + qnode True/True + qguirender all green; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.187.0 -> 3.188.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = coreutils not GUI binaries yet; optional ENOSYS left as glibc fallbacks; multi-lib dynamic linking proven) + pushed origin/master
- [x] memory file updated
