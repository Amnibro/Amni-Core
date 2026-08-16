#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CLANG=${CLANG:-clang}
LLD=${LLD:-lld-link}
CF="-target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone -Iinclude -O2 -Wall -Wextra -DWASM_KERNEL -fno-vectorize -fno-slp-vectorize"
mkdir -p build
OBJS=(
  kernel/string_efi kernel/gfx kernel/anim kernel/effects kernel/particles
  kernel/wallpaper kernel/compositor kernel/keccak kernel/reffelt kernel/qcrypto
  kernel/crypto kernel/efi_file kernel/loader kernel/loader_elf kernel/loader_pe
  kernel/loader_macho kernel/compat_win32 kernel/win32_thunks kernel/seg32 kernel/linux32 kernel/exec
  kernel/efi_syscalls kernel/amni_ud_near kernel/amniscript kernel/chacha20poly1305 kernel/x25519 kernel/x509 kernel/aesgcm kernel/rsa kernel/ec_p256 kernel/ec_p384 kernel/sha512 kernel/certverify kernel/ksubstrate kernel/linuxabi kernel/wasm kernel/wasm_engine kernel/wasm_host
  kernel/giants/crt_math kernel/giants/crt_stdio kernel/giants/crt_string kernel/giants/crt_runtime kernel/giants/win32_kernel kernel/giants/win32_com kernel/giants/crt_msvcrt kernel/giants/ntdll kernel/giants/win32_security kernel/giants/win32_display
  networking/tcp networking/ip networking/arp networking/http networking/tls networking/tls_selftest
  networking/dns networking/netstack kernel/efi_main
)
EXTRA="${EFI_EXTRA_OBJS:-}"
for f in "${EXTRA}"; do :; done
for f in "${OBJS[@]}"; do
  o=$(basename "$f")
  $CLANG $CF -c "src/$f.c" -o "build/$o.o"
done
LINK_OBJS=""
for f in "${OBJS[@]}"; do LINK_OBJS="$LINK_OBJS build/$(basename "$f").o"; done
for e in $EXTRA; do
  $CLANG $CF -c "src/$e.c" -o "build/$(basename "$e").o"
  LINK_OBJS="$LINK_OBJS build/$(basename "$e").o"
done
$LLD -subsystem:efi_application -entry:efi_main -nodefaultlib $LINK_OBJS -out:build/BOOTX64.EFI
echo "OK: build/BOOTX64.EFI $(stat -c%s build/BOOTX64.EFI) bytes"
