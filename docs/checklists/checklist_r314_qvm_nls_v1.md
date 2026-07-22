# checklist r314 QVM + GetNlsSectionPtr v1

- [x] Baseline: r312b preferred MAP×3 + PROT + NLS then #UD c000007b; set_event=0
- [x] Guardian: fix NtQueryVirtualMemory MBI; implement 0x4d GetNlsSectionPtr; stash NLS base
- [x] Backup linuxabi.c.v314.bak + efi_syscalls.c.v315.bak
- [x] r314 QEMU: heap live; past #UD c000007b; PF loop at 6ffffffef44c
- [x] r315 ZP-first before BULK
- [ ] QEMU prove R315-ZP + set_event progress
- [x] Update arch map + changelog
- [ ] User confirms done

