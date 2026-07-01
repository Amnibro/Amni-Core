#!/usr/bin/env bash
# Fetch stock Alpine WINE + its full shared-library closure and stage into build/efi_boot
# for the wine-on-Linux-abstraction bring-up (same proven recipe as fetch_node.sh).
# Wine is the Windows compat layer -> it runs the Windows GUI giants (Steam/Claude/Amni-Browse)
# without us reimplementing the Windows API. Binaries are NOT committed (this reproduces them).
# Usage: bash scripts/fetch_wine.sh   (run AFTER scripts/build_all.sh which rebuilds efi_boot)
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DL="$ROOT/build/wine_dl"
VER="v3.21"
MAIN="https://dl-cdn.alpinelinux.org/alpine/$VER/main/x86_64"
COMM="https://dl-cdn.alpinelinux.org/alpine/$VER/community/x86_64"
P="$ROOT/build/efi_boot/EFI/amni/programs"
mkdir -p "$DL"; cd "$DL"
if [ ! -f main/APKINDEX ]; then
  echo "fetch_wine: downloading APKINDEX (main+community)..."
  mkdir -p main comm
  curl -sL -o main/idx.tar.gz "$MAIN/APKINDEX.tar.gz"; tar -xzf main/idx.tar.gz -C main
  curl -sL -o comm/idx.tar.gz "$COMM/APKINDEX.tar.gz"; tar -xzf comm/idx.tar.gz -C comm
fi
cat main/APKINDEX comm/APKINDEX > IDX
# provider(so) -> package name that provides "so:<arg>"
prov(){ awk -v RS='' -v S="so:$1=" 'index($0,S){print}' IDX | grep -aoE "^P:[^ ]+" | head -1 | sed 's/^P://'; }
pkgver(){ awk -v RS='' -v PP="P:$1" 'index($0,PP"\n"){print}' IDX | grep -aoE "^V:[^ ]+" | head -1 | sed 's/^V://'; }
pkgrepo(){ if awk -v RS='' -v PP="P:$1" 'index($0,PP"\n"){f=1} END{exit !f}' main/APKINDEX; then echo "$MAIN"; else echo "$COMM"; fi; }
# D: runtime deps of a package (so:.. and bare names), space separated
deps(){ awk -v RS='' -v PP="P:$1" 'index($0,PP"\n"){print}' IDX | grep -aoE "^D:.*" | head -1 | sed 's/^D://'; }
mkdir -p root
declare -A SEEN
queue="wine"
echo "fetch_wine: resolving transitive closure from 'wine'..."
while [ -n "$queue" ]; do
  pkg="${queue%% *}"; rest="${queue#"$pkg"}"; queue="${rest# }"
  [ -z "$pkg" ] && continue
  [ -n "${SEEN[$pkg]:-}" ] && continue
  SEEN[$pkg]=1
  v=$(pkgver "$pkg"); [ -z "$v" ] && { echo "  (skip unknown pkg: $pkg)"; continue; }
  repo=$(pkgrepo "$pkg")
  if [ ! -f "$pkg.apk" ] || [ "$(stat -c%s "$pkg.apk" 2>/dev/null || echo 0)" -lt 1024 ]; then curl -sL -o "$pkg.apk" "$repo/$pkg-$v.apk" || { echo "  (dl fail: $pkg)"; continue; }; fi
  tar -xzf "$pkg.apk" -C root 2>/dev/null || true
  for d in $(deps "$pkg"); do
    case "$d" in
      so:*) p=$(prov "${d#so:}"); [ -n "$p" ] && [ -z "${SEEN[$p]:-}" ] && queue="$queue $p" ;;
      pc:*|cmd:*|/*|"!"*) : ;;
      *) base="${d%%[<>=]*}"; [ -n "$base" ] && [ -z "${SEEN[$base]:-}" ] && pkgver "$base" >/dev/null 2>&1 && queue="$queue $base" ;;
    esac
  done
done
echo "fetch_wine: fetched $(ls *.apk 2>/dev/null | wc -l) apks; staging into $P ..."
mkdir -p "$P/usr/bin" "$P/usr/lib" "$P/lib" "$P/etc" "$P/usr/share"
# shared libraries by soname into /lib + /usr/lib
n=0
for f in $(find root -name "*.so*" -type f 2>/dev/null); do
  base=$(basename "$f"); soname=$(echo "$base" | sed -E 's/(\.so(\.[0-9]+)?)\..*/\1/')
  cp -f "$f" "$P/lib/$soname" 2>/dev/null; cp -f "$f" "$P/usr/lib/$soname" 2>/dev/null; n=$((n+1))
done
# wine binaries
for b in wine wine64 wineserver wineboot winecfg wine-preloader wine64-preloader wineapploader; do
  [ -f "root/usr/bin/$b" ] && cp -f "root/usr/bin/$b" "$P/usr/bin/$b"
done
# wine's own lib tree (builtin Windows DLLs as .so + .dll) -- copy whole dir
if [ -d root/usr/lib/wine ]; then mkdir -p "$P/usr/lib/wine"; cp -rf root/usr/lib/wine/* "$P/usr/lib/wine/" 2>/dev/null || true; fi
# musl ld search path
printf '/lib:/usr/lib\n' > "$P/etc/ld-musl-x86_64.path"
echo "fetch_wine: staged $n libs; wine bins: $(ls "$P/usr/bin" | grep -c wine) ; wine libdir: $([ -d "$P/usr/lib/wine" ] && find "$P/usr/lib/wine" -type f | wc -l || echo 0) files"
ls -la "$P/usr/bin/" | grep wine || echo "  (no wine bin staged -- check fetch)"
