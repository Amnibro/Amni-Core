#!/usr/bin/env bash
# Fetch stock Alpine CPython3 + its shared-library closure + stdlib and stage into
# build/efi_boot for the Linux dynamic-exec bring-up (binaries are NOT committed to git).
# Reuses node's already-staged musl libs; adds the Python-specific closure.
# NOTE: no `set -e` -- Windows git-bash tar returns failure status on apk symlinks, which is
# harmless here (the real files extract fine; we copy the real binary, not the symlink).
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DL="$ROOT/build/python_dl"
BASE="https://dl-cdn.alpinelinux.org/alpine/v3.21/main/x86_64"
P="$ROOT/build/efi_boot/EFI/amni/programs"
mkdir -p "$DL"; cd "$DL"
[ -f APKINDEX ] || { echo "fetch_python: APKINDEX..."; curl -sL -o idx.tar.gz "$BASE/APKINDEX.tar.gz"; tar -xzf idx.tar.gz 2>/dev/null; }
PV=$(awk -v RS='' '/(^|\n)P:python3\n/' APKINDEX | grep -aoE "^V:[^ ]+" | head -1 | sed 's/^V://')
echo "fetch_python: python3 version $PV"
[ -f python3.apk ] || curl -sL -o python3.apk "$BASE/python3-$PV.apk"
mkdir -p root; tar -xzf python3.apk -C root 2>/dev/null || true
NEED="libffi.so.8 libbz2.so.1 libexpat.so.1 liblzma.so.5 libmpdec.so.4 libmpdec.so.3 libncursesw.so.6 libreadline.so.8 libpanelw.so.6 libcrypto.so.3 libssl.so.3 libz.so.1 libsqlite3.so.0 libgdbm.so.6 libgdbm_compat.so.4 libuuid.so.1 libstdc++.so.6 libgcc_s.so.1 libintl.so.8"
for so in $NEED; do
  [ -f "$so.ok" ] && continue
  pkg=$(awk -v RS='' -v S="so:$so=" 'index($0,S){print}' APKINDEX | grep -aoE "^P:[^ ]+" | head -1 | sed 's/^P://')
  ver=$(awk -v RS='' -v PP="P:$pkg" 'index($0,PP"\n"){print}' APKINDEX | grep -aoE "^V:[^ ]+" | head -1 | sed 's/^V://')
  if [ -n "$pkg" ]; then
    [ -f "$pkg.apk" ] || curl -sL -o "$pkg.apk" "$BASE/$pkg-$ver.apk"
    tar -xzf "$pkg.apk" -C root 2>/dev/null || true
    touch "$so.ok"; echo "  + $so <- $pkg-$ver"
  else
    echo "  (no provider for $so)"
  fi
done
echo "fetch_python: staging into $P ..."
mkdir -p "$P/usr/bin" "$P/usr/lib" "$P/lib" "$P/etc"
PYBIN=$(find root/usr/bin -maxdepth 1 -name 'python3.[0-9]*' -type f | head -1)
[ -z "$PYBIN" ] && PYBIN=$(find root/usr/bin -maxdepth 1 -name 'python3*' -type f | head -1)
cp -f "$PYBIN" "$P/usr/bin/python3"
echo "fetch_python: $(basename "$PYBIN") -> /usr/bin/python3 ($(stat -c%s "$P/usr/bin/python3") bytes)"
for f in $(find root -name "lib*.so.*" -type f); do
  base=$(basename "$f"); soname=$(echo "$base" | sed -E 's/(\.so\.[0-9]+)\..*/\1/')
  cp -f "$f" "$P/lib/$soname"; cp -f "$f" "$P/usr/lib/$soname"
done
for f in $(find root -name "libpython3*.so*" -type f); do
  cp -f "$f" "$P/usr/lib/$(basename "$f")"; cp -f "$f" "$P/lib/$(basename "$f")"
  echo "fetch_python: libpython $(basename "$f") ($(stat -c%s "$f") bytes)"
done
PYDIR=$(find root/usr/lib -maxdepth 1 -name "python3.*" -type d | head -1)
if [ -n "$PYDIR" ]; then
  PYVER=$(basename "$PYDIR")
  mkdir -p "$P/usr/lib/$PYVER"
  cp -rf "$PYDIR/." "$P/usr/lib/$PYVER/" 2>/dev/null
  echo "fetch_python: stdlib $PYVER -> /usr/lib/$PYVER ($(find "$P/usr/lib/$PYVER" -name '*.py' | wc -l) .py, $(find "$P/usr/lib/$PYVER" -name '*.so' | wc -l) ext .so)"
fi
printf '/lib:/usr/lib\n' > "$P/etc/ld-musl-x86_64.path"
printf "print('amni-py:'+str(1+16))\n" > "$P/pyhello.py"
printf "import sys;print('amni-pyver:'+sys.version.split()[0]);print('amni-pyplat:'+sys.platform)\n" > "$P/pyhello2.py"
printf "import json,hashlib;d=json.dumps({'a':1+16});h=hashlib.sha256(b'amni-core').hexdigest()[:8];print('amni-pyjson:'+d+' sha8:'+h)\n" > "$P/pyhello3.py"
echo "fetch_python: DONE -- $(ls "$P/usr/lib" | grep -c '\.so') libs in /usr/lib; on Amni-Core: linux /usr/bin/python3 /pyhello.py"
