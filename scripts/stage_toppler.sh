#!/usr/bin/env bash
# node-arc: stage the REAL Debian toppler (Tower Toppler / Nebulus clone, SDL2 + SDL2_mixer)
# + its asset data, with stubbed audio codecs (no audio device -> music optional). Run
# stage_sdl2.sh first for the SDL2 closure. Needs llvm-nm/llvm-ar + clang + curl + python3.
set -euo pipefail
cd "$(dirname "$0")/.."
AR="${LLVM_AR:-llvm-ar}"; command -v "$AR" >/dev/null 2>&1 || AR="/c/Users/antho/scoop/apps/llvm/current/bin/llvm-ar.exe"
NM="${LLVM_NM:-llvm-nm}"; command -v "$NM" >/dev/null 2>&1 || NM="/c/Users/antho/scoop/apps/llvm/current/bin/llvm-nm.exe"
P=build/efi_boot/EFI/amni/programs
DST=$P/lib/x86_64-linux-gnu
B=http://deb.debian.org/debian/pool/main
mkdir -p "$DST" build/topdeb
fetch(){ pool=$1; pkg=$2; d=build/topdeb/$pkg; rm -rf "$d"; mkdir -p "$d"; (cd "$d"; f=$(curl -s --max-time 25 "$B/$pool/" | grep -oE "${pkg}_[^\"]*_amd64\.deb" | grep -v dbgsym | sort -V | tail -1); [ -z "$f" ] && { echo "!! no $pkg"; exit 1; }; curl -s --max-time 120 -O "$B/$pool/$f"; "$AR" x "$f" data.tar.xz 2>/dev/null && tar xf data.tar.xz 2>/dev/null); }
fetch libs/libsdl2-mixer libsdl2-mixer-2.0-0
fetch t/toppler toppler
MIX=$(find build/topdeb/libsdl2-mixer-2.0-0 -name 'libSDL2_mixer-2.0.so.0.*' | head -1)
cp -f "$MIX" "$DST/libSDL2_mixer-2.0.so.0"
echo "  staged libSDL2_mixer"
stub(){ lib=$1; pfx=$2; syms=$("$NM" -D --undefined-only "$MIX" 2>/dev/null | grep -oE "${pfx}[A-Za-z0-9_]*" | sort -u); [ -z "$syms" ] && { echo "  $lib: no $pfx syms"; return; }; c=build/topdeb/${lib//./_}.c; printf 'void %s(void){}\n' $syms > "$c"; clang -target x86_64-unknown-linux-gnu -shared -fPIC -nostdlib -Wl,-soname,"$lib" -o "$DST/$lib" "$c"; echo "  stub $lib ($(echo $syms|wc -w) syms)"; }
stub libFLAC.so.14 FLAC__
stub libmpg123.so.0 mpg123_
stub libopusfile.so.0 op_
stub libvorbisfile.so.3 ov_
stub libxmp.so.4 xmp_
for L in libstdc++.so.6 libgcc_s.so.1 libz.so.1 libm.so.6; do s=$(find build/topdeb -name "$L" 2>/dev/null | head -1); [ -n "$s" ] && [ ! -f "$DST/$L" ] && cp -f "$s" "$DST/$L" && echo "  staged $L"; done
cp -f build/topdeb/toppler/usr/games/toppler "$P/toppler"
mkdir -p "$P/usr/share/games/toppler"
cp -f build/topdeb/toppler/usr/share/games/toppler/* "$P/usr/share/games/toppler/" 2>/dev/null || true
mkdir -p programs/rootfs/bin; cp -f build/topdeb/toppler/usr/games/toppler programs/rootfs/bin/toppler
echo "OK: toppler + SDL2_mixer + codec stubs + assets staged (run stage_sdl2.sh first)"
