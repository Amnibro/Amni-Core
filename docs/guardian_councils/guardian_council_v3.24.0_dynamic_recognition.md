# Guardian Council — v3.24.0 dynamic-ELF recognition + ENOSYS syscall radar (ANY-binary rung 1)

**Task (no-corners directive, the maintainer 2026-06-09):** toward running ANY Linux binary natively (WSL1 model). First verifiable steps of dynamic linking: (1) ENOSYS syscall-coverage RADAR — record + report unknown syscalls a real binary hits; (2) DYNAMIC-ELF RECOGNITION — detect PT_INTERP, capture+report the interpreter path. Honestly scope the interpreter-staging + full ld.so run (needs a real ld-musl/libc) as the next rung. Don't regress static ELFs (qjs); boot_smoke green; suite >=5399.

## Architect
Both changes are ADDITIVE — they don't touch the working static-PIE load/run path, so qjs/muslthread can't regress. `amni_loader_parse_elf` already knows `PT_INTERP`(3); we just capture the interp string into `amni_loaded_binary_t`. ENOSYS recording lives in `linuxabi.c`'s default case (a small dedup'd global array) + an accessor the `linux` command prints. No behavior change for known syscalls. **Approve.**

## Sentinel
This is the honest move: we are NOT faking a dynamic run. We build the recognition + the radar, verify them on real binaries (a static ELF shows a clean/known ENOSYS set; a dynamic ELF is correctly flagged with its interp path), and we state plainly that the full ld.so execution is gated on staging a real interpreter+libc (scoped next, not hand-waved). No corners. **Approve.**

## Scholar
PT_INTERP segment's p_offset/p_filesz point at a NUL-terminated path string in the file (e.g. `/lib/ld-musl-x86_64.so.1`). ET_DYN(3) with a PT_INTERP = dynamically-linked executable; ET_DYN without = static-PIE (what we run today). The radar dedups syscall numbers so a loop doesn't flood it. **Approve.**

## Engineer
loader.h += `has_interp` + `interp[64]`; loader_elf.c captures it in parse; linuxabi.c += enosys recorder/accessor; efi_main.c `linux` cmd reports interp + prints the ENOSYS list after exit. New programs/dynhello.c built `-dynamic` (ET_DYN) + staged to exercise detection. build.sh + build_all.sh staging. boot_smoke + suite stay green. **Approve.**

## Pathfinder
The radar is the single most useful tool for the whole ANY-binary climb — every real binary we try will print exactly which syscalls it needs, turning a guessing game into a checklist. Dynamic-ELF recognition is the literal first step of running stock binaries. Both compound. **Approve.**

## Verdict
**5/5 APPROVE.** ENOSYS radar + dynamic-ELF recognition (PT_INTERP capture/report), additive + verified on real binaries; full ld.so run honestly scoped next. boot_smoke green; suite >=5399.
