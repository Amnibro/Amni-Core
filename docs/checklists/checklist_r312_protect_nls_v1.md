# checklist r312 Protect + NLS v1

- [x] Scan arch map (r311c preferred MAP live; wall #UD/c000007b after nr=78/50)
- [x] Identify PE syscall map from ntdll.dll: 0x78=ProtectVirtualMemory, 0x50=InitializeNlsFiles
- [x] Guardian: implement Protect OldProtect + NLS page return
- [x] Backup linuxabi.c.v312.bak / v312b.bak
- [x] Apply patch rebuild QEMU
- [x] Prove R312-PROT×6 / R312b-NLS sz=b939e; still #UD/c000007b after NLS
- [x] Update arch map + changelog
- [ ] User confirms done
- [ ] r313: dual-ntdll / imports after preferred maps
