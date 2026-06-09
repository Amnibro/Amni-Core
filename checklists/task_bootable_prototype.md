# Phase 2 Bootable Prototype Checklist

## Guardian Proposals
- **Auron (Veteran/Architecture):** "A legacy BIOS bootloader is archaic. We must build a UEFI application. It provides direct access to PCIe configuration space and memory maps, essential for our GPU handoff."
- **Lulu (Black Mage/Logic):** "Compiling a UEFI payload with LLVM on Windows is logical. We can use the `x86_64-unknown-windows` target with the EFI subsystem linker flags. We'll need a minimal EFI header definition."
- **Wakka (Blitzball/Teamwork):** "And we need a way to test it! QEMU with OVMF firmware is the best play here. We can script it to launch our EFI file directly!"
- **Rikku (Al Bhed/Machina):** "Ooh! I'll write a super-compact EFI bootloader that prints our Amni-Core logo, sets up the basic memory map, and gets ready to talk to the GPU! Then I'll make a script to run it in QEMU!"

## Majority Ruling
Implement a UEFI bootloader (`BOOTX64.EFI`) using LLVM `clang` and `lld-link`, and create a VM launch script.

## Tasks
- [x] 1. Create `include/amni_core/efi.h` with minimal UEFI definitions.
- [x] 2. Create `src/kernel/efi_main.c` as the UEFI entry point.
- [x] 3. Update `Makefile` to build `BOOTX64.EFI` using `clang` and `lld-link`.
- [x] 4. Create `run_vm.bat` to launch QEMU with the EFI file.
- [x] 5. Update `docs/architecture-map.md` and `changelog.md`.
- [x] 6. Update `checklists/gpu-os-checklist-v1.0.md` to mark the bootable prototype as complete.