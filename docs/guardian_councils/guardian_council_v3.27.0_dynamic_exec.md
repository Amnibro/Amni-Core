# Guardian Council — v3.27.0 dynamic-exec: run a real dynamically-linked Linux binary via ld.so

**Task (no-corners directive):** run an unmodified dynamically-linked Linux ELF end-to-end through the real musl `ld.so` (the gateway to ANY Linux binary → stock Node → Claude Code). Load the staged `/lib/ld-musl-x86_64.so.1`, set up `AT_BASE` auxv, jump to the interpreter entry; keep the safe-refuse fallback. Don't regress static ELFs; boot_smoke green; suite >=5399.

## Architect
Reuse `amni_elf_load` for BOTH the exe and the interpreter. Key correctness insight: `R_X86_64_RELATIVE` is a **SET** (`*loc = base + addend`), not an add — so the loader pre-relocating is **idempotent** with `ld.so` (ld.so overwrites with the same value). So no separate no-reloc path is needed. The kernel loads exe (base A) + interp (base B), builds auxv (`AT_PHDR`=exe phdrs, `AT_ENTRY`=exe entry, `AT_BASE`=B), and jumps to **B+interp_entry**; ld.so self-relocates, relocates the exe, runs main. **Approve.**

## Sentinel
Honest + safe: if the interp file isn't staged/loadable, `do_run=0` → clean NOT-RUN (no jump into an un-libc'd entry → no #UD). The ENOSYS radar reports exactly what ld.so needed (result: NONE — the syscall surface already sufficed for a musl hello). The verification is unambiguous: the binary's own `printf` output (`dyn hello: 1+16=17`) + exit 0 only happen if ld.so fully resolved libc. **Approve.**

## Scholar
auxv: AT_PHDR(3)=exe load_base+e_phoff (PIE min_vaddr=0), AT_PHENT(4)/AT_PHNUM(5), AT_ENTRY(9)=exe entry, AT_BASE(7)=interp load_base, AT_PAGESZ(6), AT_RANDOM(25). musl's ld.so == libc (one file), so a hello needs no extra `.so` opens — exe+interp both pre-loaded by the kernel; ld.so finds them via AT_PHDR/AT_BASE. **Approve.**

## Engineer
linuxabi.h: auxv += `at_base`; linuxabi.c: build_stack emits AT_BASE(7) when nonzero, auxv_from_elf zeroes at_base; efi_main.c `linux` cmd: for has_interp, build the interp wide-path (`/`→`\`, prefix `\EFI\amni\programs\`), `amni_efi_file_read` + `amni_elf_load` it, set `laux.at_base`+jump entry, else safe-refuse. Reuses staged dynhello (v3.24) + ld-musl (v3.25). **Approve.**

## Pathfinder
This is THE gateway rung: once an unmodified dynamic binary runs through the real ld.so, "ANY Linux binary" becomes a matter of syscall coverage (the radar guides it) + staging the binary's other shared libs. Stock Node → Claude Code is now on a concrete path. **Approve.**

## Verdict
**5/5 APPROVE.** Load interp + AT_BASE + jump to ld.so (idempotent-RELATIVE reuse of amni_elf_load); safe-refuse fallback; verify by the binary's real output + exit 0 + radar. boot_smoke green; suite >=5399.
