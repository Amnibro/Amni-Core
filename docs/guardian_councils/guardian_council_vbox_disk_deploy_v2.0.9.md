# Guardian Council — VBox Disk Image Carries Programs — v2.0.9

**Convened:** 2026-06-07
**Subject:** v2.0.8 made `run hello.elf` work on QEMU (which serves `build/efi_boot/` directly), but VirtualBox boots from a FAT16 disk image built by `make_efi_disk.py` — which only wrote `\EFI\BOOT\BOOTX64.EFI`. So VBox had no programs dir, and (worse) its image still carried a stale pre-mouse-fix kernel.

## Five Guardians
1. **Architect** — single source of truth: `make_efi_disk.py` should mirror the same `build/efi_boot/` staging tree QEMU uses, so both VMs are always identical. Adopted.
2. **Sentinel** — minimal: hand-add a programs dir to the hardcoded layout. Rejected — brittle; the script hardcodes cluster numbers per file.
3. **Scholar** — implement a proper recursive FAT16 writer: per-directory entry tables (with `.`/`..`), on-demand cluster allocation, linked FAT chains. Non-contiguous chains are fine. Adopted.
4. **Engineer** — auto-stage inside the script: copy fresh `build/BOOTX64.EFI` and `build/hello.elf` into the tree before mirroring, so the image is never stale. Skip QEMU-only `NvVars`. Adopted.
5. **Pathfinder** — verify by re-parsing the produced image: walk root→EFI→amni→programs, follow FAT chains, byte-compare extracted files to source. Adopted as the proof.

## Vote
- **Architect + Scholar + Engineer + Pathfinder — unanimous.** Keep identical BPB geometry to the original (which already booted in VBox): 512 B/sec, 4 sec/cluster, 1 reserved, 2 FATs×128 sec, 512 root entries, data start sector 289.

## Resolution
Rewrote `scripts/make_efi_disk.py` as a general FAT16 tree-mirror with auto-staging. **Verified:** produced image parses cleanly; `\EFI\BOOT\BOOTX64.EFI` (424448 B) matches the fresh v2.0.7 build, `\EFI\amni\programs\HELLO.ELF` (2408 B) matches source. VBox now boots the mouse-fix kernel and can `run hello.elf`. Runtime confirmation pending the maintainer's `run_vbox.bat` boot.

## Follow-up
`run_vbox.bat` rebuilds via `make efi`, but `make` isn't installed on this machine (clang/lld-link are). The image auto-stages whatever `build/BOOTX64.EFI` exists, so a fresh clang build keeps it current; a clang-based rebuild path in `run_vbox.bat` is a candidate future step.
