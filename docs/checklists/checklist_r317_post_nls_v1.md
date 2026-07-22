# checklist r317 post-NLS ZP/PE + NLS globals v1

- [x] VBox healthy: list vms shows Amni-Core
- [x] Diagnose r316 wall: NLS → HB wait → ud2@ntdll+0x6e6b8 c000007b → SPAWN-KILL
- [x] Root leads: r314 RtlGetLocale PF; r315 ZP free-scan poison; NLS unmap after init; dual-ntdll on preferred map
- [x] Backup efi_syscalls.c / linuxabi.c → v317
- [x] R317: gate ZP ntdll/pe_mod; R317-TAIL; export amni_map_zero_ro
- [x] R317b: preferred ntdll 0x170000000 (dual-map proven) → alias-only + BSS0
- [x] R317c: R317c-NLSGLOB seed ntdll+0x99970/0x99968
- [x] R317d: R317d-NLS-KEEP refuse NLS unmap
- [x] VBox retest r317/b/c/d serials under build/
- [x] Docs: guardian + arch + changelog + this checklist
- [ ] Past c000007b / set_event (residual wall)
- [ ] User confirms done
