#!/usr/bin/env bash
# Fetch real Debian (bookworm) libxcb + deps into programs/rootfs/lib/x86_64-linux-gnu/
# (gitignored vendored binaries, like the glibc libs). Needs llvm-ar + tar + xz.
set -euo pipefail
cd "$(dirname "$0")/.."
AR="${LLVM_AR:-llvm-ar}"
command -v "$AR" >/dev/null 2>&1 || AR="/c/Users/antho/scoop/apps/llvm/current/bin/llvm-ar.exe"
DEST="programs/rootfs/lib/x86_64-linux-gnu"
mkdir -p "$DEST"
TMP="build/xdeb"; rm -rf "$TMP"; mkdir -p "$TMP"; cd "$TMP"
B="http://deb.debian.org/debian/pool/main/libx"
declare -A DEB=(
  [libxcb1_1.15-1_amd64.deb]="$B/libxcb/libxcb1_1.15-1_amd64.deb"
  [libxau6_1.0.9-1_amd64.deb]="$B/libxau/libxau6_1.0.9-1_amd64.deb"
  [libxdmcp6_1.1.5-1_amd64.deb]="$B/libxdmcp/libxdmcp6_1.1.5-1_amd64.deb"
)
for f in "${!DEB[@]}"; do
  echo "fetch $f"; curl -s --max-time 60 -o "$f" "${DEB[$f]}"
  "$AR" x "$f" data.tar.xz && tar xf data.tar.xz && rm -f data.tar.xz
done
for so in libxcb.so.1 libXau.so.6 libXdmcp.so.6; do
  cp -f "usr/lib/x86_64-linux-gnu/$so" "../../$DEST/$so" && echo "  vendored $so"
done
echo "OK: libxcb + libXau + libXdmcp -> $DEST"
