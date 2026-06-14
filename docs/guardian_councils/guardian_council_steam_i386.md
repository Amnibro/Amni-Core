# Guardian Council: run REAL Valve Steam on Amni-Core

## The wall (node-arc, real binary)
Real `steam_latest.deb` -> bootstrap `ubuntu12_32/steam` = **ELF 32-bit i386 PIE**, interp `/lib/ld-linux.so.2`, closure = 32-bit glibc only (libc/libdl/libm/libpthread/librt). Amni-Core ran it -> "ELF load failed" (machine != EM_X86_64). Steam's entry process is unavoidably i386 (launcher hard-codes ubuntu12_32; 64-bit only appears in downstream scout runtime + steamwebhelper).

## Leverage discovered
Amni-Core ALREADY runs real i386 user code: `win32gui.exe`/`win32hi.exe` are PE32 Intel i386, executed via `seg32.c` compat-mode (GDT 32-bit CS + far-jump from long mode, return to 64-bit kernel). The hardest primitive (enter 32-bit mode, run real i386 binary) is proven.

## Guardians
- **Architect:** Reuse seg32 compat-mode as the i386 execution substrate; add an i386-Linux ABI layer parallel to the x86-64 one (don't fork the whole kernel). APPROVE.
- **Sentinel:** i386 path must be gated/safe — never run an i386 image as 64-bit. Loader accepts+maps but run is guarded until the ABI exists. APPROVE.
- **Scholar:** i386 Linux syscalls use `int 0x80` with a DISTINCT syscall-number table (not x86-64 numbers) and i386 register convention (eax=nr, ebx,ecx,edx,esi,edi,ebp). Need an i386->amni translation table. NOTED.
- **Engineer:** Entry binary closure is tiny (just glibc) -> fast first-light once ABI exists. Mem must map in low 4GB for 32-bit pointers. NOTED (low-4GB alloc = a rung).
- **Pathfinder:** Climb order: (1) loader accept+map i386 [DONE v3.201], (2) low-4GB image alloc, (3) compat-mode entry w/ i386 SysV stack (argc/argv/envp/auxv 32-bit), (4) int 0x80 IDT gate + i386 syscall translation, (5) vendor 32-bit ld-linux.so.2 + i386 glibc, (6) first-light real steam -> log gaps -> climb (mmap32/futex/clone/net self-update/X/SDL/Vulkan downstream).

## Verdict
Unanimous: the wall is i386 execution; the foundation (seg32) exists; climb rung-by-rung with the real Steam binary as the test. Majority rules -> proceed.
