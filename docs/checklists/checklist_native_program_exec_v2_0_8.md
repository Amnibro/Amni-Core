# Checklist — First Native Guest Program Runs v2.0.8

Task: Make `run hello.elf` actually execute (deploy a guest program; fix the broken non-PIE build).

- [x] Scan execution path: `run`/`wine` shell cmds (efi_main.c:2101/2196) → `amni_elf_load`/`amni_pe_load` → `amni_exec_elf`/`amni_exec_pe`
- [x] Diagnose: no program deployed to `\EFI\amni\programs\`; `build.sh` produced non-PIE ET_EXEC that the loader can't relocate (`efi_alloc` = AllocateAnyPages; loader relocates ET_DYN only)
- [x] Convene guardian council (`guardian_council_native_program_exec_v2.0.8.md`) — static-PIE unanimous
- [x] Backup originals → `backups/build.sh.v2.0.7.bak`, `backups/run_vm.bat.v2.0.7.bak`
- [x] Build `hello.elf` as static-PIE — verified ET_DYN (e_type=3), x86_64, entry 0x12a0, 2408 bytes
- [x] Fix `programs/build.sh` recipe (static-PIE + lld + correct include path)
- [x] Stage `hello.elf` → `build/efi_boot/EFI/amni/programs/hello.elf` (QEMU path)
- [x] Auto-build+stage programs in `run_vm.bat` on every launch
- [x] Update changelog → v2.0.8, architecture-map section 3.4
- [ ] **User verification:** `run_vm.bat`, then in the OS terminal type `ls` (should list hello.elf) and `run hello.elf` → expect "Hello from Amni-Core!" + "ELF binary execution is WORKING." + exit code 0
- [ ] **Next iteration (v2.0.9):** generalize `make_efi_disk.py` to deploy the programs dir so VirtualBox gets it too
