# checklist r316 UD skip + VBox prove v1

- [x] VBox healthy: list vms shows Amni-Core
- [x] VBox baseline r316a: preferred MAP×2 + NTDLL-ALIAS + PROT + NLS + heap; wall #UD c000007b post-NLS
- [ ] Backup efi_syscalls.c.v316.bak
- [ ] amni_ud_dump: skip 0x0f0b ud2 in wine PE range (return rip+2)
- [ ] Rebuild EFI + VBox retest
- [ ] Docs update
- [ ] User confirms done
