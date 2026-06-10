# Guardian Council — v3.47.0: executing code under a non-identity window CR3 (the native-loader execution model)

## The question
v3.45 proved read/write through a non-identity vaddr→phys window. The native ET_EXEC Claude Code must *execute* at vaddr 0x200000 (firmware-occupied) AND, while running, touch identity-mapped memory (kernel syscall code, mmap pages, stack). Prove that execution model before wiring the 233MB loader.

## Evidence (verified live)
- Generalized `amni_sub_map_window(vaddr_base, size, phys_base) → cr3`: resident multi-2MiB-page window into separate tables (g_win2_*), identity-maps the first 16 GiB elsewhere.
- `amni_sub_run_window_probe(vaddr, phys)`: writes an 8-byte stub to `phys` (identity), maps vaddr→phys, switches CR3, **calls the stub at the window vaddr**; the stub reads+increments+writes an identity-mapped scratch and returns 17. `pgrun` → result code **0x1 = OK** ("WINDOW EXEC VERIFIED"), firmware CR3 restored, boot services intact.
- **Bug found + fixed:** the kernel is compiled with the **Win64 ABI** (`x86_64-unknown-windows`), so the first integer arg is in **RCX**, not RDI. The stub initially read `[rdi]` (SysV) → the identity self-test returned garbage (code `-10`). Fixed the stub to read `[rcx]` (`8B 01 …`) → pass. (The actual guest ELF still uses SysV — it's entered via the existing `amni_linux_run` asm jump that sets up the Linux ABI; only kernel-C→stub calls are Win64.)

## Guardians
- **Architect:** This is the last unproven primitive. With read/write (v3.45) + execute + mixed identity-access (here), the paging-window approach is fully validated. The native loader is now mechanical: map the window, load segments, switch CR3 across `amni_linux_run`'s jump, restore on exit.
- **Sentinel:** GATED `pgrun`/`pgwin` (manual, not autorun) → boot_smoke safe regardless. The exec window vaddr is 0x200000 (verified NOT to hold the executing kernel code — the switch+call+restore ran cleanly). 2 MiB pages, no NX on the window (executable). LESSON recorded: Win64 ABI (RCX) for any hand-written stub the kernel calls.
- **Scholar:** Executing from a fresh page is fine (linuxjit v3.20 already proved EfiLoaderData is no-NX/executable). The stub touching identity memory while CR3=window confirms the guest↔kernel memory model: the window remaps only [vaddr,vaddr+size); everything else stays identity, so syscalls/mmap/stack work.
- **Engineer:** New `amni_sub_map_window` + `amni_sub_run_window_probe` (ksubstrate.c), `pgrun` cmd (efi_main.c), `scripts/qpgrun.ps1`. No existing path touched.
- **Pathfinder:** Next (v3.48.0): wire it — loader_elf ET_EXEC → alloc contiguous block + `amni_sub_map_window` over [min,max] + copy segments to identity-phys + set a global window CR3; `amni_linux_run` switches CR3 before the jump + restores after the exit longjmp; prove on a tiny `-Ttext=0x200000` static ET_EXEC, then the 233MB native claude.

## Verdict (5–0)
Ship the window-exec proof + generalized map. The execution model is real (a stub at 0x200000 ran from fresh phys and exited cleanly). No fakery.
