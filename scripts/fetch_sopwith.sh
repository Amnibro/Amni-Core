#!/usr/bin/env bash
# Fetch the REAL Debian sopwith (classic SDL2 biplane game; needs only libSDL2+libc+libm)
# into the gitignored rootfs/bin. node-arc: run a real unmodified binary. Run
# scripts/stage_sdl2.sh too (sopwith links libSDL2). Needs llvm-ar + curl + tar + xz.
set -euo pipefail
cd "$(dirname "$0")/.."
AR="${LLVM_AR:-llvm-ar}"; command -v "$AR" >/dev/null 2>&1 || AR="/c/Users/antho/scoop/apps/llvm/current/bin/llvm-ar.exe"
B=http://deb.debian.org/debian/pool/main/s/sopwith
TMP=build/sopwithdeb; rm -rf "$TMP"; mkdir -p "$TMP"; cd "$TMP"
f=$(curl -s --max-time 25 "$B/" | grep -oE "sopwith_[^\"]*_amd64\.deb" | grep -v dbgsym | sort -V | tail -1)
[ -z "$f" ] && { echo "!! no sopwith deb"; exit 1; }
curl -s --max-time 90 -O "$B/$f"
"$AR" x "$f" data.tar.xz 2>/dev/null && tar xf data.tar.xz 2>/dev/null
mkdir -p ../../programs/rootfs/bin
[ -f usr/games/sopwith ] && cp -f usr/games/sopwith ../../programs/rootfs/bin/sopwith && echo "  vendored bin/sopwith from $f"
echo "OK: real sopwith -> programs/rootfs/bin/sopwith (also run stage_sdl2.sh; stage via build_all.sh)"
