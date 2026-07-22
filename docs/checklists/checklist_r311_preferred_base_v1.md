# checklist r311 preferred base v1

- [x] Diagnose MAP-EMPTY: FIXED high unbacked return after AllocateAddress fail
- [x] Patch efi_syscalls FIXED prot!=0 high VA → map_high/pool/-12
- [x] Scope low VA out (r311 broke boot; r311c high-only)
- [x] Backup efi_syscalls.c.v311.bak + linuxabi.c.v311.bak
- [x] QEMU: R311-FIXED-POOL×3 preferred MAPOK MZ/PE RELOC=0
- [x] Update arch map + changelog
- [ ] User confirms done
- [ ] r312: c000007b after preferred maps
