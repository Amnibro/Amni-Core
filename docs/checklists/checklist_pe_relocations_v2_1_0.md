# Checklist — PE Base Relocations v2.1.0

Task: Apply PE base relocations in `amni_pe_load` so a PE loaded at a non-preferred address (AllocateAnyPages) runs.

- [x] Diagnose: `amni_pe_load` skipped `.reloc`; PE loads at `load_base != image_base` → absolute refs broken (same class as the v2.0.8 non-PIE ELF bug)
- [x] Convene guardian council (`guardian_council_pe_relocations_v2.1.0.md`)
- [x] Backup original → `backups/loader_pe.c.v2.0.9.bak`
- [x] Implement DIR64 base relocation (data dir [5]): walk `.reloc` blocks, apply `delta = load_base - image_base`, bounds-checked against `total_size`
- [x] Build a real relocatable test PE `programs/wintest.c` → `build/wintest.exe` (PE32+, 2 DIR64 relocs)
- [x] Write host harness `tests/test_pe_reloc.c` — loads PE, walks reloc table, asserts each DIR64 target points into the loaded image
- [x] Build + run harness: **2/2 DIR64 fixups correct — PASS**
- [x] Recompile `loader_pe.c` with EFI flags + relink kernel → `BOOTX64.EFI` (clean)
- [x] Update changelog → v2.1.0, architecture-map
- [ ] **Next (v2.1.1):** IAT import resolution + kernel32 thunks (GetStdHandle/WriteFile/WriteConsoleA/ExitProcess/GetLastError) → run a real `hello.exe` via `wine`
