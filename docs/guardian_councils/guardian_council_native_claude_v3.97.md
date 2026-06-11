# Guardian Council — v3.97.0: fork+exec launcher runs a DYNAMIC/interp ELF

Question: extend the serial fork+exec launcher so the cow: child can execve() a DYNAMICALLY-LINKED ELF (ET_DYN + PT_INTERP /lib/ld-musl) — the class of binary that real apps (busybox, node, a browser) actually are. The non-cow path already loads the interp; wire it for the cow path.

## Architect
Crucial realization: a PIE/ET_DYN program is loaded by the ELF loader via plain `alloc` (efi_alloc, identity memory) — NOT via `g_win_alloc`/the 0x200000 COW window (that branch is only for non-PIE ET_EXEC). So for a dynamic exec, BOTH the program and the interp (ld-musl, also ET_DYN) land in identity memory, which is mapped under the child CR3 `g_win3` (identity except the 0x200000 window). The child can therefore run the dynamic program directly — the COW window is simply unused for this case, and `cow_exec_alloc` is never even called. VERDICT: the only real work is (1) let the cow branch fall THROUGH the existing has_interp handling (load ld-musl identity, set AT_BASE, jentry=interp entry) instead of returning early, and (2) pass the REAL auxv to the cow jump so ld-musl can self-relocate + find the program's PHDRs.

## Sentinel
The signature of `amni_linux_cow_exec_jump` gains an auxv param — only one caller (lx_execve_cb), and the static cases (forkexec/forkexec2) now pass their real auxv (harmless: a static ET_EXEC ignores AT_BASE/AT_PHDR). Re-verify forkexec + forkexec2 + node after the change. The non-cow execve path is untouched. Gate still `cowx`.

## Scholar
ld-musl needs AT_PHDR (program's program headers), AT_PHENT, AT_PHNUM, AT_ENTRY, AT_BASE (the interp's own load base, for its self-relocation), AT_RANDOM. `amni_linux_auxv_from_elf` computes phdr=load_base+e_phoff; for a PIE loaded identity, load_base == runtime base, so AT_PHDR is the correct runtime vaddr. `build_stack` already emits all these; bump the reserved stack slot count to cover the optional AT_BASE pair.

## Engineer
Minimal: (1) cow_exec_jump takes `const amni_linux_auxv_t* aux`, uses it (fallback za); (2) lx_execve_cb — remove the early cow return, add the cow jump AFTER the has_interp block passing &eaux; (3) programs/forkexec3.c (execs /dynhello, the existing ET_DYN musl "dyn hello: 1+16=17"); (4) qforkexec3.ps1 (port 55622, longer drain for ld-musl). Watch the probe regex: "1+16" needs the `+` escaped in PowerShell -match.

## Pathfinder
This is the rung that matters most for the GUI goal: real apps are dynamic. Proving a cow: child can fork+exec an ld-musl program (relocated + run + reaped) is the template for launching busybox/node/eventually a browser as an isolated child process. Low risk (serial path, gated, the dynamic loader path is already proven for the top-level `linux` command).

## Decision
UNANIMOUS: fall through to has_interp + pass real auxv. VERIFIED `linux cow:/forkexec3` → `dyn hello: 1+16=17` (ld-musl relocated + ran dynhello in the COW child) + `forkexec3-prog-17 launched` (parent reaped), exit 0, ENOSYS none; boot_smoke PASS, forkexec + forkexec2 + node green. Shipped v3.97.0.
