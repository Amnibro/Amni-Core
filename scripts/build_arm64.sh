#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CLANG=${CLANG:-clang}
LLD_LINK=${LLD_LINK:-lld-link}
LD_LLD=${LD_LLD:-ld.lld}
OBJCOPY=${OBJCOPY:-llvm-objcopy}
HC=${HC:-$([ -x "$HOME/ai/amni-lang/helium/build/hc" ] && echo "$HOME/ai/amni-lang/helium/build/hc" || ([ -x /mnt/data/ai/amni-lang/helium/build/hc ] && echo /mnt/data/ai/amni-lang/helium/build/hc || ([ -x "$HOME/ai/amni-lang/he-web-mips/build/hc" ] && echo "$HOME/ai/amni-lang/he-web-mips/build/hc" || command -v hc)))}
mkdir -p build/aa64_efi build/aa64_elf
EFI_CF="-target aarch64-unknown-windows -ffreestanding -fshort-wchar -Iinclude/helium_efi -O2 -w -fno-builtin -fno-vectorize -fno-slp-vectorize"
ELF_CF="-target aarch64-unknown-none-elf -ffreestanding -fshort-wchar -Iinclude/helium_efi -O2 -w -fno-builtin -fno-vectorize -fno-slp-vectorize"
AA64_MODS=(gf17 sha512 amniscript chacha20poly1305 x25519 aesgcm rsa keccak ec_p256 ec_p384 string_efi crypto reffelt qcrypto he_pqe certverify x509 arp ip dns netstack tcp http httpc tls anim effects particles wallpaper compositor efi_file gfx_fonts gfx glyphs inflate he_gfx he_ui he_lang he_gpu he_vfs he_hub hal_dtb hal_conn hal_touch hal_pci_drv amni_comms amni_suite_ui he_diag he_img_dec he_web_dom he_web_sites he_browser he_agent aichat he_vk_spirv he_steam_vk he_control efi_hid efi_skin efi_hw_aa64 efi_term efi_apps efi_main)
$CLANG -target aarch64-unknown-windows -c arch/aarch64/hw_aa64.S -o build/aa64_efi/hw_aa64.o
$CLANG -target aarch64-unknown-none-elf -c arch/aarch64/hw_aa64.S -o build/aa64_elf/hw_aa64.o
$CLANG -target aarch64-unknown-none-elf -c arch/aarch64/boot_rpi.S -o build/aa64_elf/boot_rpi.o
EFI_OBJS="build/aa64_efi/hw_aa64.o"
ELF_OBJS="build/aa64_elf/boot_rpi.o build/aa64_elf/hw_aa64.o"
for m in "${AA64_MODS[@]}"; do
  "$HC" build "helium/$m.he" -o "build/he_$m.c"
  $CLANG $EFI_CF -c "build/he_$m.c" -o "build/aa64_efi/he_$m.o"
  $CLANG $ELF_CF -c "build/he_$m.c" -o "build/aa64_elf/he_$m.o"
  EFI_OBJS="$EFI_OBJS build/aa64_efi/he_$m.o"
  ELF_OBJS="$ELF_OBJS build/aa64_elf/he_$m.o"
done
"$HC" build "helium/arm64_raw_boot.he" -o "build/he_arm64_raw_boot.c"
$CLANG $ELF_CF -c "build/he_arm64_raw_boot.c" -o "build/aa64_elf/he_arm64_raw_boot.o"
ELF_OBJS="$ELF_OBJS build/aa64_elf/he_arm64_raw_boot.o"
$LLD_LINK -subsystem:efi_application -entry:efi_main -nodefaultlib $EFI_OBJS -out:build/BOOTAA64.EFI
$LD_LLD -T arch/aarch64/linker_rpi.ld -nostdlib -o build/kernel8.elf $ELF_OBJS
$OBJCOPY -O binary build/kernel8.elf build/kernel8.img
echo "OK: build/BOOTAA64.EFI $(stat -c%s build/BOOTAA64.EFI) bytes (ARM64 UEFI: Pi 4/5 EDK2 + Snapdragon UEFI phones)"
echo "OK: build/kernel8.img $(stat -c%s build/kernel8.img) bytes (ARM64 Linux-Image header: RPi native + U-Boot + Android fastboot)"
