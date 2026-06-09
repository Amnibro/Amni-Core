# Booting Amni-Core from a USB flash drive

Amni-Core is a UEFI application OS: the firmware loads `\EFI\BOOT\BOOTX64.EFI`
directly from a FAT-formatted flash drive (the removable-media fallback path).
No bootloader install, no partitioning ceremony.

## Requirements
- A 64-bit **UEFI** PC (anything post-~2012). BIOS/CSM-only machines won't boot it.
- A USB flash drive you can erase (≥128 MB; the image is small).
- **Secure Boot OFF** — the kernel is unsigned. (Firmware setup → Security → Secure Boot → Disabled.)

## Build
```
bash scripts/build_all.sh
```
This produces `build/efi_boot/` containing `\EFI\BOOT\BOOTX64.EFI` plus the guest
programs under `\EFI\amni\programs\` (hello.elf, hellowin.exe, wincalc.exe, hellomac).

## Write the USB (Windows, easiest)
```
# Preview first (no writes) — confirms it found the right removable drive:
powershell -ExecutionPolicy Bypass -File scripts\make_usb.ps1 -DriveLetter E

# Then actually write it (ERASES drive E:):
powershell -ExecutionPolicy Bypass -File scripts\make_usb.ps1 -DriveLetter E -Force
```
The script refuses anything that isn't a USB/SD drive and refuses the system disk.

## Write the USB (manual / Rufus / Linux / macOS)
Any method that gives you a **FAT32** volume works — just copy the tree:
1. Format the USB as **FAT32**.
2. Copy the entire contents of `build/efi_boot/` to the root of the USB, so you end up with:
   ```
   <USB>\EFI\BOOT\BOOTX64.EFI
   <USB>\EFI\amni\programs\hello.elf
   <USB>\EFI\amni\programs\hellowin.exe
   <USB>\EFI\amni\programs\wincalc.exe
   <USB>\EFI\amni\programs\hellomac
   ```
   (Linux/macOS: `cp -r build/efi_boot/EFI /media/<usb>/`)

## Boot it
1. Insert the USB, reboot.
2. Open the firmware **boot menu** (commonly F12, F10, F9, or ESC — varies by vendor).
3. Choose the USB / "UEFI: <USB name>".
4. You should land in the Amni-Core desktop + shell.

## Try it once you're in
At the shell:
- `help` — command list
- `ls` — list `\EFI\amni\programs\`
- `run hello.elf` — execute a native Linux-ABI ELF
- `wine hellowin.exe` — execute a real Windows PE
- `wine wincalc.exe` — PE that heap-allocates and sums 1..100
- `mac hellomac` — execute a macOS Mach-O

## If it doesn't boot
- Re-check **Secure Boot is OFF**.
- Some firmwares only show the USB if it's FAT32 (not exFAT/NTFS) — reformat FAT32.
- Try a different USB port (rear/USB-2 ports are sometimes more reliable in firmware).
- A few firmwares need the file at `\EFI\BOOT\BOOTX64.EFI` exactly (the script does this).
- Tested in QEMU + VirtualBox; real-hardware firmwares vary. Report what screen you get.
