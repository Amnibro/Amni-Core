# Guardian Council — PE Import (IAT) Resolution — v2.1.1

**Convened:** 2026-06-07
**Subject:** With base relocations done (v2.1.0), the next blocker to running a real Windows `.exe` is the import table: a PE's calls to `kernel32!WriteFile` etc. go through the IAT, which the loader never populated.

## Toolchain note
No Windows SDK `kernel32.lib` on this machine (link of a kernel32-importing exe fails), but `llvm-dlltool` is present — so a real import library is synthesized from a `.def`, letting us link a genuine PE with a proper import table for verification.

## Five Guardians
1. **Architect** — keep import resolution a separate function (`amni_pe_resolve_imports`) called after `amni_pe_load`, not folded into the loader signature (preserves the existing call site + macho parity). Adopted.
2. **Sentinel** — support import-by-name and import-by-ordinal; use ILT (OriginalFirstThunk) for lookup, write into IAT (FirstThunk). Fall back to IAT as lookup if ILT is absent. Adopted.
3. **Scholar** — a resolver callback `uint64_t resolve(const char* dll, const char* func)` decouples the parser from the kernel32 shim (testable with a sentinel resolver). Adopted.
4. **Engineer** — bounds-check every RVA (descriptor, name, ILT/IAT slot) against `memory_size`; cap descriptor and slot counts. A malformed import table must not write OOB. Adopted.
5. **Pathfinder** — **host-verify**: synthesize kernel32.lib, build `hello_win.exe` importing GetStdHandle/WriteFile/ExitProcess, resolve with a sentinel resolver, assert every IAT slot holds a sentinel and names parsed correctly. Adopted as proof.

## Vote
- **Unanimous.**

## Resolution & Verification
Implemented `amni_pe_resolve_imports`. Built `programs/hello_win.c` → `hello_win.exe` (real kernel32 import table via `llvm-dlltool`-synthesized lib). Host harness `tests/test_pe_imports.c`: **import_count=3; resolved kernel32.dll!{ExitProcess,GetStdHandle,WriteFile}; 3/3 IAT slots bound to resolver sentinels — PASS.** Reloc regression (v2.1.0) still PASS. Kernel relinks clean.

## Next (v2.1.2)
The runnable milestone: kernel32 thunks (plain C, kernel is Win64 ABI) for GetStdHandle/WriteFile/WriteConsoleA/ExitProcess/GetLastError; route output to the terminal; `ExitProcess` → `exec.c` longjmp (add `amni_exec_exit`). Wire the `wine` command in `efi_main.c` to call `amni_pe_resolve_imports(... resolver ...)` then `amni_exec_pe`. Stage `hello_win.exe`. Then `wine hello_win.exe` prints + exits (user runtime test in VM).
