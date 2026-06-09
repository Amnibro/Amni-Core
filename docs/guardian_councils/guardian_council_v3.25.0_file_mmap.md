# Guardian Council — v3.25.0 file-backed mmap (ANY-binary: toward ld.so)

**Task:** Add file-backed `mmap(fd,offset)` — the capability `ld.so` needs to map shared-library segments. Today `efi_sys_mmap` is anonymous-only and linuxabi case 9 drops fd(a4)/offset(a5). Add a separate fd-aware `sys_mmap_fd` (don't break the shared `sys_mmap` used by the Amni-ABI guest path + internal callers); verify via a raw-syscall test that mmaps a staged file and checks the bytes. Then attempt to obtain a real ld-musl; scope honestly if unavailable. Don't regress; boot_smoke green; suite >=5399.

## Architect
`sys_mmap` is referenced by exec.c's Amni-ABI trampoline (fixed 4-arg cast) + several internal `efi_sys_mmap(0,…,0,0)` callers — changing its signature is invasive and risky. Cleaner: a NEW `sys_mmap_fd(addr,len,prot,flags,fd,offset)` used only by linuxabi case 9. It calls the existing anonymous `efi_sys_mmap` to get pages, then (when not MAP_ANONYMOUS and fd is a readable FK_FILE) copies the file bytes from `g_files[fd].data + offset` into the mapping. Additive, zero blast radius. **Approve.**

## Sentinel
Honest + bounded: a read-opened fd already holds the whole file in `g_files[fd].data`/`.size`, so the copy is a clamped memcpy (offset<size, n=min(avail,len)). MAP_FIXED/exact-addr is NOT honored (AllocateAnyPages) — that's a real `ld.so` limitation, disclosed and scoped, not faked. The verification reads bytes back from the mapping and compares to a known string — pass/fail is unambiguous. **Approve.**

## Scholar
Linux x86-64 mmap(9): a0 addr, a1 len, a2 prot, a3 flags, a4 fd, a5 offset. MAP_ANONYMOUS=0x20, MAP_PRIVATE=0x02, MAP_FIXED=0x10, PROT_READ=1. anonymous (fd=-1 / 0x20 set) → zeroed pages (current behavior). file-backed → pages + file content. **Approve.**

## Engineer
exec.h += `sys_mmap_fd`; efi_syscalls.c += `efi_sys_mmap_fd` + api hook; linuxabi case 9 → `sys_mmap_fd((void*)a0,a1,(int)a2,(int)a3,(int)a4,a5)` (fallback to sys_mmap if unset). New `programs/linuxmmap.c` (open staged file → mmap(fd,0) → compare bytes); stage a known `mmaptest.txt`; build.sh + build_all.sh. New `scripts/qmmap.ps1` (no net). boot_smoke + suite green. **Approve.**

## Pathfinder
File-backed mmap is a hard prerequisite for `ld.so` (it maps libc's segments from the file). Landing + verifying it now removes a definite blocker and is independently useful (any binary that mmaps a file). The MAP_FIXED gap is the next precise thing to close for full dynamic linking. **Approve.**

## Verdict
**5/5 APPROVE.** Add fd-aware `sys_mmap_fd` (additive), verify file-backed mmap on a staged file; attempt ld-musl obtain, scope if unavailable; MAP_FIXED scoped. boot_smoke green; suite >=5399.
