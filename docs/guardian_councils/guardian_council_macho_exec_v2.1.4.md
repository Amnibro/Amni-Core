# Guardian Council — Native Mac (Mach-O) Execution + SysV Guest ABI (v2.1.4)

**Question:** How do we make Amni-Core run a real macOS Mach-O program natively, completing the Windows/Linux/Mac trio the amni-core spec promises, without regressing the proven `wine` (PE) path?

## Findings going in
- `run` (ELF) and `wine` (PE) execute end-to-end; Mach-O has only a *parser* (`amni_loader_parse_macho`) — no segment-mapping loader, no `amni_macho_load`, no shell command.
- Latent ABI bug: the guest API table (`amni_kernel_api_t`) is documented "passed in RDI (SysV ABI)", but `efi_sys_write` et al. are compiled Win64 (kernel target `x86_64-unknown-windows`). A SysV guest calling `api->sys_write(fd,buf,len)` passes args in RDI/RSI/RDX; the Win64 callee reads RCX/RDX/R8 → garbage. This affects the **Linux ELF path too** and is why `hello.elf` was never host-verified for correct output.

## Guardians

**Architect** — Mach-O execution should reuse, not duplicate. macOS x86_64 *is* SysV, identical to Linux ELF. So `amni_macho_load` should produce the same `amni_loaded_image_t` as `amni_elf_load`, and execution should reuse `amni_exec_elf` verbatim. One entry handoff, one exit path. ✔ Vote: reuse `amni_exec_elf`.

**Sentinel** — `__PAGEZERO` is a trap: a 4 GiB segment at vmaddr 0, filesize 0. If the loader computes the image span over all segments it allocates 4 GiB and min_vaddr=0, breaking entry math. Loader MUST skip `__PAGEZERO`. Also bounds-check every segment fileoff+filesize ≤ size and vmaddr inside the computed span. ✔ Vote: skip PAGEZERO, bound every copy.

**Scholar** — The ABI mismatch is real and must be fixed where the boundary is: inside `amni_exec_elf`. Build a SysV guest table of `__attribute__((sysv_abi))` trampolines that forward to the Win64 kernel callbacks. This is the *only* place the Win64↔SysV boundary is crossed for SysV guests; the PE path (Win64 guest, Win64 callbacks) never touches it. ✔ Vote: trampolines in exec.c, leave `wine` untouched.

**Engineer** — Must stay host-verifiable like the PE path. Build a freestanding PIE Mach-O with `clang -target x86_64-apple-macos11 ... -Wl,-e,_start` + `ld64.lld` (confirmed available). Host test maps it executable (VirtualAlloc PAGE_EXECUTE_READWRITE) and runs it through `amni_macho_load`→`amni_exec_elf` with a Win64 capture callback — exactly mirroring the real kernel (Win64) running a SysV guest. Green test = the mechanism is real, not hypothetical. ✔ Vote: real Mach-O, real exec, capture output.

**Pathfinder** — Scope discipline. This iteration = load + execute a console Mach-O that writes a string and exits. NOT: dyld chained fixups / bind opcodes (no external dylib symbols in a freestanding PIE), Objective-C runtime, or LC_UNIXTHREAD register-state entry (LC_MAIN suffices for modern exes). Those are honest future work. ✔ Vote: minimal console Mach-O, document the boundary.

## Decision (unanimous)
1. `amni_macho_load` in `loader_macho.c` — segment-mapping loader mirroring `amni_elf_load`, skipping `__PAGEZERO`, entry from LC_MAIN.
2. Fix the SysV guest ABI inside `amni_exec_elf` via `sysv_abi` trampolines → fixes Linux ELF and enables Mac, PE path untouched.
3. `mac <file>` shell command mirroring `run`/`wine`.
4. Guest `hello_mac.c` + `crt0_mac.c` + `build_mac.sh`; host test `test_macho_run.c`. Also add `test_elf_run.c` to prove the ABI fix on the ELF leg.
5. Honest scope note in changelog: freestanding PIE only; no dyld bind/chained-fixups yet.
