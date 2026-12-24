#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CLANG=${CLANG:-clang}
LLD=${LLD:-lld-link}
HC=${HC:-$([ -x "$HOME/ai/amni-lang/helium/build/hc" ] && echo "$HOME/ai/amni-lang/helium/build/hc" || ([ -x /mnt/data/ai/amni-lang/helium/build/hc ] && echo /mnt/data/ai/amni-lang/helium/build/hc || ([ -x "$HOME/ai/amni-lang/he-web-mips/build/hc" ] && echo "$HOME/ai/amni-lang/he-web-mips/build/hc" || command -v hc)))}
CF="-target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone -Iinclude -O2 -Wall -Wextra -DWASM_KERNEL -fno-vectorize -fno-slp-vectorize"
HE_CF="-target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone -Iinclude/helium_efi -O2 -w -fno-builtin -fno-vectorize -fno-slp-vectorize"
mkdir -p build
HE_MODS=(gf17 loader stdcall32 sha512 amniscript chacha20poly1305 x25519 aesgcm rsa keccak ec_p256 ec_p384 string_efi crypto reffelt qcrypto he_pqe certverify x509 arp ip dns netstack tcp http tls tls_selftest anim effects particles wallpaper compositor compat_win32 loader_macho loader_elf loader_pe ntdll win32_com win32_security win32_kernel win32_display crt_msvcrt crt_string crt_runtime crt_stdio crt_math efi_file wasm wasm_engine wasm_host amni_ud_near seg32 winproc console glyphs homefs nettcp httpc aichat inflate install updater exec linux32 ksubstrate gfx_fonts gfx win32_th_core win32_th_gui win32_th_sys win32_th_net he_gfx he_ui he_lang he_gpu he_vfs he_hub hal_dtb hal_conn hal_touch hal_pci_drv amni_comms amni_suite_ui he_diag he_img_dec he_web_dom he_web_sites he_browser he_agent he_vk_spirv he_steam_vk he_control efi_sys_fd efi_sys_vm linuxabi linuxproc efi_hid efi_skin efi_hw efi_exec efi_term efi_apps efi_main)
HE_BANK=" win32_th_core win32_th_sys win32_th_gui win32_th_net win32_com win32_security win32_display win32_kernel crt_stdio crt_runtime crt_msvcrt crt_string crt_math ntdll exec linux32 efi_exec loader_pe seg32 "
OBJS=()
EXTRA="${EFI_EXTRA_OBJS:-}"
for f in "${EXTRA}"; do :; done
LINK_OBJS="build/hw.o build/hw_main.o"
$CLANG -target x86_64-unknown-windows -c arch/x86_64/hw.S -o build/hw.o
$CLANG -target x86_64-unknown-windows -c arch/x86_64/hw_main.S -o build/hw_main.o
for m in "${HE_MODS[@]}"; do
  "$HC" build "helium/$m.he" -o "build/he_$m.c"
  $CLANG $HE_CF -c "build/he_$m.c" -o "build/he_$m.o"
  [[ "$HE_BANK" == *" $m "* ]] && LC_ALL=C sed -i 's/\.bss\x00\x00\x00\x00/.wbnk$m\x00/g' "build/he_$m.o"
  LINK_OBJS="$LINK_OBJS build/he_$m.o"
done
for f in "${OBJS[@]}"; do
  o=$(basename "$f")
  $CLANG $CF -c "src/$f.c" -o "build/$o.o"
  LINK_OBJS="$LINK_OBJS build/$o.o"
done
for e in $EXTRA; do
  $CLANG $CF -c "src/$e.c" -o "build/$(basename "$e").o"
  LINK_OBJS="$LINK_OBJS build/$(basename "$e").o"
done
$LLD -subsystem:efi_application -base:0x20000000 -entry:efi_main -nodefaultlib $LINK_OBJS -out:build/BOOTX64.EFI
echo "OK: build/BOOTX64.EFI $(stat -c%s build/BOOTX64.EFI) bytes (helium: ${HE_MODS[*]})"
