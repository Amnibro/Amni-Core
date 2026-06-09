# Guardian Council — v3.29.0 stock Node first-contact + mmap MAP_FAILED fix

**Task (no-corners, real target):** attempt stock Alpine Node (52 MB, 17-lib closure) via the dynamic-exec path; capture exactly how far it gets + the precise gap; fix what's quick. Don't regress; boot_smoke green; suite >=5399.

## Architect
Node is huge (52 MB binary + ICU/OpenSSL/libstdc++... 17 libs across 14 apks) — too big to commit (~90 MB), so stage via a reproducible `fetch_node.sh` into the gitignored build image; commit only the script + tooling. The dynamic-exec loader (v3.27) carries node + ld.so; the open question is whether ld.so can load the .so closure. **Approve.**

## Sentinel
Honest first-contact: ld.so loaded the 52 MB node + entered, attempted all 19 libs, **ENOSYS none** (syscall surface sufficient through load). A `linuxopen` probe proved open/fstat/read/mmap/MAP_FIXED all work on the staged libs in isolation. The lib-load failure was masked as "No error information" because `efi_sys_mmap` returned NULL on failure while musl checks `==MAP_FAILED` — a real bug. Fixed (return -ENOMEM); musl now reports the true error ("Exec format error"), the precise next gap. No faking — node does NOT run yet; that's stated. **Approve.**

## Scholar
musl mmap wrapper: a raw return in [-4095,-1] => errno set + MAP_FAILED; 0 is a valid low address, NOT an error — so returning NULL on failure made musl read a bogus header at 0. Returning (void*)-12 (-ENOMEM) is correct. ENOEXEC now = map_library's ELF/segment validation under the full ld.so sequence — the focused next debug. **Approve.**

## Engineer
efi_syscalls.c: efi_sys_mmap returns -ENOMEM not NULL on alloc failure; efi_sys_mmap_fd propagates -errno. New tooling: programs/linuxopen.c (+ build.sh + build_all staging), scripts/qnode.ps1, scripts/fetch_node.sh (no binaries committed). suite + boot_smoke green. **Approve.**

## Pathfinder
This converts "Node is hard" into a concrete, instrumented map: node + ld.so + 19 libs load with zero missing syscalls; the one remaining gap is ld.so's map_library returning ENOEXEC for shared libs. The dependency closure + the MAP_FAILED fix + the probe tooling de-risk the next rungs and give a clean error to chase. **Approve.**

## Verdict
**5/5 APPROVE.** Stock-Node first-contact (loaded via ld.so, 0 missing syscalls) + the MAP_FAILED correctness fix (now musl reports ENOEXEC, the precise next gap) + reproducible tooling; node binaries not committed. Honest: node not running yet. boot_smoke green; suite >=5399.
