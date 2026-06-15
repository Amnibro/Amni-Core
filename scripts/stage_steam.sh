#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
P=build/efi_boot/EFI/amni/programs
STEAMBIN=build/steam_recon/bootstrap/ubuntu12_32/steam
G32=build/glibc32/lib/i386-linux-gnu
[ -f "$STEAMBIN" ] || { echo "MISSING $STEAMBIN (run steam recon first)"; exit 1; }
[ -d "$G32" ] || { echo "MISSING i386 glibc $G32"; exit 1; }
mkdir -p "$P/lib/i386-linux-gnu" "$P/lib" "$P/home/.steam" "$P/home/Steam" "$P/home/steam/logs"
cp "$STEAMBIN" "$P/steam"
for l in ld-linux.so.2 libc.so.6 libdl.so.2 libm.so.6 libpthread.so.0 librt.so.1 libresolv.so.2 libnss_files.so.2 libnss_dns.so.2; do
  cp "$G32/$l" "$P/lib/i386-linux-gnu/$l"
done
cp "$G32/ld-linux.so.2" "$P/lib/ld-linux.so.2"
bash scripts/stage_certs.sh
if [ -f "$P/bin/sh" ]; then echo "  bin/sh present"; else bash scripts/build_tests32.sh >/dev/null 2>&1 || echo "  WARN bin/sh build skipped (zig?)"; fi
echo "OK: staged real i386 Steam bootstrap (/steam) + i386 glibc closure + certs + home tree"
ls -la "$P/steam" "$P/lib/ld-linux.so.2" "$P/bin/sh" 2>/dev/null
