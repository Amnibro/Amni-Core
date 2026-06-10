# Guardian Council — v3.48.0: the full native ET_EXEC loader (paging-window) — a real binary at 0x200000 runs

## The milestone
A real ET_EXEC binary linked at `0x200000` (the OVMF-occupied address that blocked native Claude Code in v3.41) now loads and runs end-to-end via the paging window. `linux /exectest` → "Loaded REAL Linux ELF, entry=0x200000" → **"exec-win-17"** → exit 0, ENOSYS none.

## What was wired (all verified live on exectest)
- **`amni_linux_run` CR3 switch:** globals `g_lx_win_cr3`/`g_lx_fw_cr3` + `amni_linux_set_win_cr3`. At entry it saves the firmware CR3; if a window CR3 is set, the asm jump prepends `movq win_cr3,%%cr3` before `cli`/rsp/jmp so the guest runs under the window tables; the exit-longjmp (`jv!=0`) branch restores the firmware CR3 first, then clears the window + restores MSRs/segments. The guest's syscalls (LSTAR→our entry), the scheduler, mmap, and stack all run under the window CR3 — fine, because everything except the binary's linked range is identity-mapped.
- **`loader_elf` ET_EXEC path:** instead of `AllocateAddress` (fails for firmware-occupied ranges), round `[min_vaddr,max_vaddr]` to 2 MiB, call a new `g_win_alloc(vstart,span)` hook → `efi_alloc` a fresh contiguous block + `amni_sub_map_window(vstart,span,phys)` + `amni_linux_set_win_cr3(cr3)`; copy PT_LOAD to `phys+(vaddr-vstart)` (identity write); set `win_exec=1` and `entry_addr = linked e_entry` (the guest runs at linked vaddrs under the window CR3).
- **`AT_PHDR` for has-interp ET_EXEC:** scan PT_PHDR for its linked `p_vaddr` (so ld-musl finds the exe's program headers under the window CR3) — needed for the real claude.
- **exectest:** a tiny `clang -static -no-pie -Wl,-Ttext=0x200000` raw-syscall write+exit ELF (programs/exectest.c) proves the path on a small binary first.

## Guardians
- **Architect:** This is the no-corners path — a real native ET_EXEC at a firmware address runs as itself, no relocation, no emulation. The window CR3 is active only during the guest run and restored on exit. ET_DYN binaries (node/busybox/dynhello) are untouched (they take the `alloc` branch; g_lx_win_cr3 stays 0).
- **Sentinel:** boot_smoke/flagship/busybox/node must stay green (ET_DYN path unchanged; win_exec only triggers for ET_EXEC). loader_elf is host-tested → suite must stay green (it did — win_exec field is additive). The CR3 machinery only activates when an ET_EXEC sets the window.
- **Scholar:** Win64-ABI lesson (v3.47) didn't bite here — the guest is entered via the asm jump (Linux/SysV). The exit path correctly restores CR3 before touching MSRs. The 233MB claude needs the same path + the interp (ET_DYN identity, mapped) + correct AT_PHDR (added) + enough RAM (-m 2048).
- **Engineer:** New hook `amni_elf_set_window_alloc` + `lx_window_alloc` (efi_main) + `win_exec` field. exectest added to programs/build.sh + build_all staging.
- **Pathfinder:** With exectest proven, the native claude is the same machinery at scale. Whatever it hits next (Bun threads under window CR3, the interp, size) the serial traces show — and it's the road to a working Claude Code on Amni-Core.

## Verdict (5–0)
Ship the native ET_EXEC loader (verified on exectest) + AT_PHDR fix. Report the claude attempt honestly. No fakery — exec-win-17 printed from a binary at 0x200000.
