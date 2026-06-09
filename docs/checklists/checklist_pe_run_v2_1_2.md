# Checklist — Run a Real Windows .exe via `wine` v2.1.2

Task: kernel32 thunks + exit path + `wine` wiring → a real Windows PE runs and prints.

- [x] Convene guardian council (`guardian_council_pe_run_v2.1.2.md`)
- [x] Backup `exec.c`, `efi_main.c` → `backups/*.v2.1.1.bak`
- [x] `amni_exec_exit(int)` in `exec.c` + prototype in `exec.h` (longjmp back into `amni_exec_pe`)
- [x] New `win32_thunks.c` + `win32_thunks.h`: GetStdHandle/WriteFile/WriteConsoleA/ExitProcess/GetLastError/SetLastError (plain C = Win64 ABI) + `amni_win32_resolve` + output/exit setters; unknown imports → no-op stub
- [x] Wire `wine` path in `efi_main.c`: init syscall ctx, set output=`sys_write` + exit=`amni_exec_exit`, `amni_pe_resolve_imports(...)`, then `amni_exec_pe`
- [x] Add `win32_thunks.c` to the Makefile `efi:` target (compile + link); add to the clang build command
- [x] Compile all changed objects + relink → `BOOTX64.EFI` (clean)
- [x] **Execute the real PE through the full pipeline (host):** "Hello from a real Windows .exe running on Amni-Core!" exit 0 — **PASS**
- [x] `programs/build_win.sh` (canonical recipe via `llvm-dlltool`-synthesized kernel32.lib) → `hellowin.exe` (8.3-clean name)
- [x] Stage `hellowin.exe` to both VMs; auto-stage in `make_efi_disk.py` + `run_vm.bat`; verify it's in the VBox image (HELLOWIN.EXE matches source)
- [x] Update changelog → v2.1.2, architecture-map
- [ ] **User verification:** `run_vm.bat` / `run_vbox.bat`, then `wine hellowin.exe` → expect the message printed + exit 0
- [ ] **Next:** GPU-native pillar (promote PM4/SDMA off the sim backend), or extend kernel32 surface for richer programs
