# Checklist: Steam i386 arc — rung 1 (loader accept + map) v3.201.0

- [x] node-arc recon: real steam_latest.deb -> ubuntu12_32/steam = i386 PIE, interp /lib/ld-linux.so.2
- [x] First-light capture: linux /steam -> "ELF load failed" (the real wall)
- [x] Discover leverage: seg32 already runs real PE32 i386 (win32gui/win32hi)
- [x] Backup loader_elf.c -> backups/loader_elf.c.v3.201.bak
- [x] amni_elf_load: branch to load_elf32 for ELFCLASS32+EM_386 (alloc+copy PT_LOAD+R_386_RELATIVE)
- [x] 32-bit parse: record PT_INTERP + PT_GNU_STACK (was 64-bit-only)
- [x] efi_main: guard run path on !is_64bit -> report i386 status, NOT RUN (safe)
- [x] Build OK + boot_smoke PASS
- [x] Verify: linux /steam -> "Loaded REAL Linux ELF entry=0x781D3000; i386 loaded+mapped; interp=/lib/ld-linux.so.2; NOT RUN (safe)"
- [x] council + changelog + commit/push

## Remaining rungs (next)
- [ ] Low-4GB image+stack alloc for 32-bit pointer addressability
- [ ] Compat-mode entry (seg32) with i386 SysV stack: argc/argv/envp/auxv 32-bit layout
- [ ] int 0x80 IDT gate + i386->amni syscall-number translation table
- [ ] Vendor 32-bit ld-linux.so.2 + i386 glibc (libc/libdl/libm/libpthread/librt)
- [ ] First-light real steam bootstrap -> log gaps -> climb
