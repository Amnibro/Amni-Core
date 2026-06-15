#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CL="clang --target=i386-unknown-linux-gnu -ffreestanding -nostdlib -fno-pie -fno-stack-protector -O2"
ZIG="${ZIG:-/c/Users/antho/scoop/apps/zig/current/zig.exe}"
OUT=build/efi_boot/EFI/amni/programs
mkdir -p build
for p in forkiso execiso thread32 fork32 hi32; do
  [ -f "programs/$p.c" ] || continue
  $CL -c "programs/$p.c" -o "build/$p.o"
  ld.lld -m elf_i386 -e _start -o "build/$p" "build/$p.o"
  cp "build/$p" "$OUT/$p"
  echo "built+staged (raw i386) $p"
done
$CL -c programs/exectgt.c -o build/exectgt.o && ld.lld -m elf_i386 -e _start -o build/x build/exectgt.o && cp build/x "$OUT/x" && echo "built+staged (raw i386) x (exec target)"
for p in pthr32 pthrsem xcon32 forkpipe forkexecpipe sockwriter sockmsg; do
  [ -f "programs/$p.c" ] || continue
  "$ZIG" cc -target x86-linux-musl -static -pie -fPIE -O2 -o "build/$p" "programs/$p.c"
  cp "build/$p" "$OUT/$p"
  echo "built+staged (musl static-pie i386) $p"
done
if [ -f programs/tinysh.c ]; then
  mkdir -p "$OUT/bin"
  "$ZIG" cc -target x86-linux-musl -static -pie -fPIE -O2 -o build/sh programs/tinysh.c
  cp build/sh "$OUT/bin/sh"
  echo "built+staged (musl static-pie i386) bin/sh (tinysh: -c command runner for Steam updater child)"
fi
echo "OK: i386 test programs built + staged"
