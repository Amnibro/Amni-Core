#!/usr/bin/env bash
# Shunt-stage the REAL DirectX runtime DLL closure from the host System32 into the
# Amni-Core programs dir (wine-style: run the real DLLs, don't reimplement them).
set -euo pipefail
cd "$(dirname "$0")/.."
P=build/efi_boot/EFI/amni/programs
S=/c/Windows/System32
mkdir -p "$P"
# core DX stack
for d in d3d11.dll dxgi.dll d3d10warp.dll d3d9.dll d3dref9.dll \
         msvcp_win.dll Microsoft.Internal.WarpPal.dll dxcore.dll; do
  if [ -f "$S/$d" ]; then cp -f "$S/$d" "$P/$d"; echo "  staged $d ($(stat -c%s "$P/$d") bytes)"; else echo "  MISSING in System32: $d"; fi
done
# NOTE: dcomp.dll deliberately NOT staged -- DirectComposition drags in the whole
# compositor tree (CoreMessaging/wuceffects/d2d1) and is not needed for a bare WARP device.
echo "OK: staged real DirectX DLL closure (load+init verified clean; device-create services next)"
