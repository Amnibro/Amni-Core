#!/usr/bin/env bash
# Fetch the dillo web browser + its full dependency closure from Debian bookworm
# and stage into programs/rootfs (then build_all.sh + the GUI launch run it).
# dillo is FLTK-based -> a real web browser with a bounded dep set (no cairo/gtk/chromium).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DL="$ROOT/build/browser_dl"
MIRROR="http://deb.debian.org/debian"
cd "$DL"
[ -f Packages ] || { curl -sL -o Packages.gz "$MIRROR/dists/bookworm/main/binary-amd64/Packages.gz"; gunzip -kf Packages.gz; }
PKGS="dillo libfltk1.3 libjpeg62-turbo libpng16-16 libssl3 zlib1g libstdc++6 libgcc-s1 libfontconfig1 libxft2 libfreetype6 libexpat1 libxcursor1 libxfixes3 libxinerama1 libxrender1 fonts-dejavu-core"
fn(){ awk -v RS='' -v P="\nPackage: $1\n" 'index("\n"$0,P){print}' Packages | grep -m1 "^Filename:" | awk '{print $2}'; }
rm -rf root; mkdir -p root
for p in $PKGS; do
  f=$(fn "$p")
  if [ -z "$f" ]; then echo "  [WARN] $p not found in index"; continue; fi
  deb="$(basename "$f")"
  [ -f "$deb" ] || { echo "  fetch $p ..."; curl -sL -o "$deb" "$MIRROR/$f"; }
  python build_mesadeb_unpack.py "$deb" root >/dev/null 2>&1 || python "$ROOT/build/mesadeb/unpack.py" "$deb" root >/dev/null 2>&1 || { echo "  [WARN] extract $deb failed"; }
  echo "  staged-deb $p ($deb)"
done
echo "=== copying .so + binary + fonts into rootfs ==="
mkdir -p "$ROOT/programs/rootfs/lib/x86_64-linux-gnu" "$ROOT/programs/rootfs/bin" "$ROOT/programs/rootfs/etc/fonts" "$ROOT/programs/rootfs/usr/share/fonts/truetype/dejavu"
find root -path '*/lib/x86_64-linux-gnu/*.so*' -exec cp -f {} "$ROOT/programs/rootfs/lib/x86_64-linux-gnu/" \; 2>/dev/null || true
[ -f root/usr/bin/dillo ] && cp -f root/usr/bin/dillo "$ROOT/programs/rootfs/bin/dillo" && echo "  dillo binary staged"
find root -name 'DejaVuSans*.ttf' -exec cp -f {} "$ROOT/programs/rootfs/usr/share/fonts/truetype/dejavu/" \; 2>/dev/null || true
# minimal fontconfig config pointing at the dejavu dir
cat > "$ROOT/programs/rootfs/etc/fonts/fonts.conf" <<'EOF'
<?xml version="1.0"?>
<!DOCTYPE fontconfig SYSTEM "fonts.dtd">
<fontconfig>
  <dir>/usr/share/fonts</dir>
  <cachedir>/tmp/fontconfig</cachedir>
  <match target="pattern"><test qual="any" name="family"><string>sans-serif</string></test><edit name="family" mode="assign" binding="same"><string>DejaVu Sans</string></edit></match>
</fontconfig>
EOF
echo "  fontconfig + dejavu staged"
echo "=== staged libs ==="; ls "$ROOT/programs/rootfs/lib/x86_64-linux-gnu/" | grep -iE "fltk|jpeg|png|ssl|crypto|freetype|fontconfig|xft|expat|xcursor|xfixes|xinerama" | head -30
echo "DONE: run build_all.sh (or build_efi + stage), then linux /usr/bin/dillo"
