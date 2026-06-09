# Guardian Council — Critical SFS GUID fix + autorun (v2.1.8)

**How we got here:** trying to prove the booted OS *runs programs*, keystroke injection into the GUI proved fragile (F1 arrives as scancode 0x05, keys double via PS/2+ConIn). So we added a deterministic path — a boot-time `autorun.txt` — and it surfaced the real bug.

## The bug (Sentinel)
`EFI_SFS_GUID` in `efi_file.h` was `{0x0964e5b2,...}` — but the EFI Simple File System Protocol GUID is `964E5B22-6459-11D2-...`, i.e. the first field must be `0x964e5b22`. A digit was shifted (almost certainly copied from the adjacent *FileInfo* GUID, which legitimately starts `0x09576e92`). **Consequence:** the OS could never locate the filesystem, so `amni_efi_file_init` always returned "not available" and `run`/`ls`/`cat`/autorun all silently failed. This is exactly why v2.0.8's `run hello.elf` was only ever "pending user verification" — it could not have worked. This would have failed on the maintainer's real USB too. One-character class of fix; load-bearing.

## Verification (Engineer)
Caught only because we boot-test now. After the fix, QEMU+OVMF serial shows: `EFI SFS: OK` → `autorun.txt` read (14 B) → **`Hello from Amni-Core!`** (ELF) → **`...real Windows .exe...`** (PE) → **`...real macOS Mach-O...`** (Mach-O). All three compat families execute on the *real boot path*, off the (virtual) USB. `boot_smoke.ps1` now reports `filesystem mounted: yes` and `autorun programs: N ran`.

## autorun design (Architect / Pathfinder)
- `\EFI\amni\autorun.txt`: one `run`/`wine`/`mac <file>` per line, `#` comments, capped at 16 lines, resolved from `\EFI\amni\programs\`. Output → terminal + serial. Self-contained (`autorun_one` mirrors the proven shell handlers), runs once just before the main loop, no-op if the file is absent. `build_all.sh` ships a 3-line demo so first boot shows all three families running.
- Scope discipline: did NOT touch the keyboard double-input issue (PS/2+ConIn both deliver) — it needs careful work with a real keyboard, not a speculative change before the deadline. Logged for later.

## Outcome
- Fixed `EFI_SFS_GUID` → filesystem mounts; programs load from disk.
- Added autorun startup scripts (real feature + deterministic exec proof).
- Proven in QEMU: boot → mount FS → load → execute Windows/Linux/Mac programs. Full suite 5399/0 unaffected. Backups: `efi_file.h.v2.1.7.bak`, `efi_main.c.v2.1.7.bak`.
