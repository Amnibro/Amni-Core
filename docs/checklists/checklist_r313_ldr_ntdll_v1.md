# checklist r313 skip LDR-NEW + ntdll alias v1

- [x] Diagnose: R309-PEB-LDR-NEW after first preferred MAP wipes LDR mid-load; dual ntdll 6ffffff vs 170000000
- [x] Guardian: pem_n>0 skip NEW; MAP path fix_ldr only; alias ntdll MAP to unix image
- [ ] Backup + apply + rebuild + QEMU
- [ ] Prove R313-SKIP-NEW / NTDLL-ALIAS / no PEB-LDR-NEW after MAP; past c000007b
- [ ] Docs update
- [ ] User confirms done
