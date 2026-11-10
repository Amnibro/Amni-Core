#!/bin/bash
# Build a freestanding macOS Mach-O test program for the `mac` command.
# macOS x86_64 uses the System V AMD64 ABI, identical to the Linux ELF guest,
# so the same amni.h API table + amni_exec_elf execute it. PIE, no dyld fixups.
# 8.3-clean name (no extension) so the no-LFN VBox FAT image resolves it.
set -e
OUTDIR="${OUTDIR:-../build}"
CLANG="${CLANG:-clang}"
echo "Building hellomac (Mach-O, freestanding static-PIE)..."
$CLANG -target x86_64-apple-macos11 \
    -nostdlib -ffreestanding -fPIC -fuse-ld=lld \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -Wl,-e,_start -Wl,-no_fixup_chains \
    -O2 -I. -o "$OUTDIR/hellomac" \
    crt0_mac.c hello_mac.c
SIZE=$(stat -c%s "$OUTDIR/hellomac" 2>/dev/null || stat -f%z "$OUTDIR/hellomac" 2>/dev/null)
echo "Built: $OUTDIR/hellomac ($SIZE bytes)"
