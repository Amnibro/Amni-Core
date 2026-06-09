# Guardian Council — PE Base Relocations — v2.1.0

**Convened:** 2026-06-07
**Subject:** Toward running real Windows `.exe`s via `wine`. `amni_pe_load` skipped base relocations ("YOLO test" comment) and assumed base-address-matching. But `efi_alloc` uses `AllocateAnyPages`, so a PE loads at `load_base != image_base` and every absolute pointer is wrong — same root failure that broke non-PIE ELF in v2.0.8.

## Five Guardians
1. **Architect** — relocations are the foundation; imports/IAT come next. Land relocs as a clean standalone step. Adopted.
2. **Sentinel** — implement only `IMAGE_REL_BASED_DIR64` (type 10) — the only reloc type a PE32+ EXE emits in practice. Adopted (skip HIGHLOW/32-bit).
3. **Scholar** — apply `delta = load_base - image_base` to each DIR64 target: walk the `.reloc` blocks (PageRVA, BlockSize, uint16 entries: 4-bit type + 12-bit offset). Adopted.
4. **Engineer** — bounds-check every block and target against `total_size` so a malformed `.reloc` can't write OOB. Adopted.
5. **Pathfinder** — **verify with a host harness**, not just a compile: build a real relocatable PE with two `&global` pointers (forces DIR64 relocs), load it at a non-preferred base, assert each fixup now points inside the loaded image. Adopted as proof.

## Vote
- **Unanimous.** PE relocations land in `amni_pe_load`; verification via `tests/test_pe_reloc.c` + `programs/wintest.c`.

## Resolution & Verification
Implemented DIR64 base relocation in `amni_pe_load`. Built `wintest.exe` (PE32+, ImageBase 0x140000000, `.reloc` with 2 DIR64 entries). Host harness loaded it at 0x15fceec9c60 and confirmed **2/2 DIR64 fixups point into [load_base, load_base+size) — PASS**. Kernel relinks clean. This is fully host-verified (no VM needed).

## Next (v2.1.1)
Import (IAT) resolution: parse the import directory, bind each `kernel32` import to a C thunk (the kernel is built `-target x86_64-unknown-windows`, so plain C functions already use the Win32 x64 ABI — no asm thunks). Minimal surface: `GetStdHandle`, `WriteFile`, `WriteConsoleA`, `ExitProcess`, `GetLastError`. Route output to the terminal, `ExitProcess` to the exec.c longjmp. Then a real `hello.exe` prints and exits.
