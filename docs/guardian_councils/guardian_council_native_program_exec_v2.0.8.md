# Guardian Council — First Native Guest Program Runs — v2.0.8

**Convened:** 2026-06-07
**Subject:** The OS has a full execution path (`run <elf>` / `wine <exe>` → loader → exec.c) but `run hello.elf` fails: no program was ever deployed to `\EFI\amni\programs\`, and the one build recipe produces a binary the loader can't run.

## Findings
- `make_efi_disk.py` (VBox image) deploys only `\EFI\BOOT\BOOTX64.EFI` — no programs dir.
- QEMU (`run_vm.bat`) serves files from the host dir `build/efi_boot/`; it staged `BOOTX64.EFI` + a `test.exe` but never `hello.elf`.
- `programs/build.sh` built **non-PIE ET_EXEC** linked at 0x200000. But `efi_alloc` uses `AllocateAnyPages`, so binaries load at an arbitrary address, and `amni_elf_load` applies relocations **only for ET_DYN (PIE)**. A non-PIE binary's absolute references break → crash.

## Five Guardians
1. **Architect** — one staging dir (`build/efi_boot`) as the single source of truth feeding both QEMU (direct) and VBox (image). Adopt for QEMU now; generalize `make_efi_disk.py` for VBox next iteration.
2. **Sentinel** — just drop a prebuilt `hello.elf` in the dir. Insufficient: a non-PIE binary still won't run.
3. **Scholar (root cause)** — build **static-PIE** (ET_DYN). Then the loader's `R_X86_64_RELATIVE` path relocates it to `load_base` and RIP-relative code is position-independent. This is the correctness key.
4. **Engineer** — automate build+stage in `run_vm.bat` and fix `build.sh`, so the deployed binary never drifts from source.
5. **Pathfinder** — verify ELF `e_type==3` (DYN) and that the loader accepts it before claiming done.

## Vote
- **Scholar (static-PIE) — unanimous on correctness.** Architect (staging) + Engineer (automation) adopted for the QEMU path. VBox image generalization deferred to v2.0.9.

## Resolution
Build `hello.elf` as static-PIE; fix `programs/build.sh`; stage into `build/efi_boot/EFI/amni/programs/` and auto-build+stage in `run_vm.bat`. Confirmed: `hello.elf` is now ET_DYN, entry 0x12a0, 2408 bytes. Runtime check pending user boot: `run hello.elf` should print "Hello from Amni-Core!" via the syscall API table. VBox disk-image deploy = next iteration.
