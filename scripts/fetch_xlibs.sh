#!/usr/bin/env bash
# Fetch the REAL Debian (bookworm) shared-library closure for real X11 GUI client
# binaries (xeyes and friends), + the xeyes binary itself, into the gitignored
# rootfs. Driven by actually running the binary and logging the missing .so each
# time (node-arc method). Needs llvm-ar + tar + xz + curl.
set -euo pipefail
cd "$(dirname "$0")/.."
AR="${LLVM_AR:-llvm-ar}"; command -v "$AR" >/dev/null 2>&1 || AR="/c/Users/antho/scoop/apps/llvm/current/bin/llvm-ar.exe"
B=http://deb.debian.org/debian/pool/main
DEST=programs/rootfs/lib/x86_64-linux-gnu; mkdir -p "$DEST"
TMP=build/realdeb; rm -rf "$TMP"; mkdir -p "$TMP"; cd "$TMP"
# poolpath  binary-package-name  (newest .xz amd64 deb auto-picked)
SPECS=(
  "x/x11-apps x11-apps"
  "libx/libxi libxi6" "libx/libxext libxext6" "libx/libxrender libxrender1"
  "libx/libxmu libxmu6" "libx/libxt libxt6" "libx/libx11 libx11-6" "libx/libx11 libx11-xcb1"
  "libx/libxaw libxaw7" "libx/libxpm libxpm4"
  "libs/libsm libsm6" "libi/libice libice6"
  "libx/libxcb libxcb-damage0" "libx/libxcb libxcb-xfixes0" "libx/libxcb libxcb-present0" "libx/libxcb libxcb-shape0"
  "libb/libbsd libbsd0" "libm/libmd libmd0" "u/util-linux libuuid1" "g/glibc libc6"
)
for spec in "${SPECS[@]}"; do
  set -- $spec; pool="$1"; pkg="$2"
  f=$(curl -s --max-time 25 "$B/$pool/" | grep -oE "${pkg}_[^\"]*_amd64\.deb" | grep -v dbgsym | sort -V | tail -1)
  [ -z "$f" ] && { echo "  !! no deb for $pkg in $pool"; continue; }
  curl -s --max-time 90 -O "$B/$pool/$f"
  "$AR" x "$f" data.tar.xz 2>/dev/null && tar xf data.tar.xz 2>/dev/null && rm -f data.tar.xz
  echo "  fetched $f"
done
# vendor every .so.N (X libs) + the glibc libm/libdl/libpthread/librt
find usr/lib/x86_64-linux-gnu -name 'lib*.so.*' 2>/dev/null | while read s; do cp -f "$s" "../../$DEST/$(basename "$s")"; done
for so in libm.so.6 libdl.so.2 libpthread.so.0 librt.so.1 libuuid.so.1; do
  s=$(find . -path '*x86_64-linux-gnu*' -name "$so" 2>/dev/null | head -1); [ -n "$s" ] && cp -f "$s" "../../$DEST/$so"; done
[ -f usr/bin/xeyes ] && cp -f usr/bin/xeyes "../../programs/rootfs/bin/xeyes" && echo "  vendored bin/xeyes"
for rb in ico oclock xwininfo xprop xcalc; do [ -f usr/bin/$rb ] && cp -f usr/bin/$rb "../../programs/rootfs/bin/$rb" && echo "  vendored bin/$rb"; done
xaw=$(find usr -name 'libXaw7.so.7.*' 2>/dev/null | head -1); [ -n "$xaw" ] && cp -f "$xaw" "../../$DEST/libXaw.so.7" && echo "  vendored libXaw.so.7 (soname) from $(basename "$xaw")"
mkdir -p "../../programs/rootfs/app-defaults"; for ad in XCalc XCalc-color XClock; do [ -f etc/X11/app-defaults/$ad ] && cp -f etc/X11/app-defaults/$ad "../../programs/rootfs/app-defaults/$ad"; done; echo "  vendored X11 app-defaults"
echo "OK: real X11 lib closure + xeyes -> $DEST (run a real binary, read the missing-.so log, add it here)"
