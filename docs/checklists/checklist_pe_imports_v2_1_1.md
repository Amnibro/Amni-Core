# Checklist — PE Import (IAT) Resolution v2.1.1

Task: Parse the PE import directory and bind the IAT via a resolver callback.

- [x] Convene guardian council (`guardian_council_pe_imports_v2.1.1.md`)
- [x] Toolchain: no SDK kernel32.lib, but `llvm-dlltool` present → synthesize import lib from `.def`
- [x] Add `amni_pe_resolver_fn` typedef + `amni_pe_resolve_imports` prototype to `loader.h`
- [x] Implement `amni_pe_resolve_imports` in `loader_pe.c`: walk import descriptors, ILT (or IAT fallback) lookup, by-name + by-ordinal, write resolved addrs into IAT, bounds-checked
- [x] Build real test fixture: `programs/hello_win.c` + synthesized `kernel32.lib` → `build/hello_win.exe` (genuine import table)
- [x] Host harness `tests/test_pe_imports.c` with sentinel resolver
- [x] Run: import_count=3; kernel32.dll!{ExitProcess,GetStdHandle,WriteFile}; 3/3 IAT slots bound — **PASS**
- [x] Reloc regression (`test_pe_reloc`) still PASS
- [x] Relink kernel → `BOOTX64.EFI` (clean)
- [x] Update changelog → v2.1.1, architecture-map
- [ ] **Next (v2.1.2):** kernel32 thunks + `amni_exec_exit` + wire `wine` path → run `hello_win.exe` for real (user VM test)

Note: rollback baseline for loader_pe.c = `backups/loader_pe.c.v2.0.9.bak` (pre-reloc, pre-imports original).
