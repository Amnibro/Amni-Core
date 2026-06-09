# Guardian Council — Run a Real Windows .exe via `wine` — v2.1.2

**Convened:** 2026-06-07
**Subject:** The runnable milestone. Relocations (v2.1.0) + IAT resolution (v2.1.1) are done. Wire the kernel32 thunks + exit path + `wine` command so a real Windows PE actually executes.

## Five Guardians
1. **Architect** — thunks live in a new `win32_thunks.c` (not folded into compat_win32.c, which is the ctx-based NT surface). A resolver maps import names → thunk addresses. Adopted.
2. **Sentinel** — minimal kernel32 surface for a console program: GetStdHandle, WriteFile, WriteConsoleA, ExitProcess, GetLastError, SetLastError. Unknown imports → a safe no-op stub. Adopted.
3. **Scholar** — the kernel is built `-target x86_64-unknown-windows`, so plain C functions already use the Win64 ABI — the IAT can point straight at them, no assembly thunks. Adopted.
4. **Engineer** — route output through the existing `gKernelApi.sys_write` (same sink ELF programs use → terminal + serial). `ExitProcess` → new `amni_exec_exit` → longjmp back into `amni_exec_pe`. Wire the `wine` path to init the syscall ctx, set output/exit hooks, resolve imports, then exec. Adopted.
5. **Pathfinder** — **prove it by actually executing**: run the real PE through the whole pipeline on the host (same loader/exec/thunk code that's in BOOTX64.EFI). Adopted.

## Vote
- **Unanimous.**

## Resolution & Verification
Added `win32_thunks.c/.h` (thunks + resolver), `amni_exec_exit` in `exec.c`, and wired the `wine` path in `efi_main.c`. Built a genuine kernel32-importing PE.

**Ran it end-to-end through load → relocate → IAT-bind → exec on the host** (the exact kernel sources, compiled host-side):
```
PROGRAM OUTPUT: Hello from a real Windows .exe running on Amni-Core!
--- process exited, code=0 ---
```
The PE called `GetStdHandle`→`WriteFile`→`ExitProcess(0)` through the bound IAT and longjmp'd back cleanly. (The earlier host crash was only DEP/NX on `malloc` memory — UEFI `AllocatePages` returns executable pages, so the OS path is fine; switched to `VirtualAlloc(PAGE_EXECUTE_READWRITE)` for the host test.) Kernel compiles + links. `hellowin.exe` (8.3-clean name so the no-LFN VBox image resolves it) deployed to both VMs.

## Notes / next
- A real `.exe` runs. The `wine` path's terminal output uses the same `sys_write` the ELF `run` path already uses, so in-VM behavior should match the host proof — user confirms with `wine hellowin.exe`.
- The 8.3 limitation in `make_efi_disk.py` (no LFN) is worked around by naming; LFN support is a future enhancement.
- This closes the core Windows-compat arc (reloc + IAT + thunks + exec). GPU-native execution is the next major roadmap pillar.
