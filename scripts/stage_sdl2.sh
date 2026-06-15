#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
P=build/efi_boot/EFI/amni/programs
DST=$P/lib/x86_64-linux-gnu
SRC=programs/rootfs/lib/x86_64-linux-gnu
SDL=$SRC/libSDL2-2.0.so.0
M=http://deb.debian.org/debian/pool/main
mkdir -p build/sdl2deb "$DST"
cp "$SDL" "$DST/"
for r in libwayland-client.so.0 libffi.so.8 libXrender.so.1 libXext.so.6 libXi.so.6; do [ -f "$SRC/$r" ] && cp "$SRC/$r" "$DST/" || true; done
unpack(){ python3 - "$1" "$DST" "$2" <<'PY'
import sys,lzma,gzip,tarfile,io,os,subprocess
deb=open(sys.argv[1],'rb').read(); outdir=sys.argv[2]; pat=sys.argv[3]; i=8
while i<len(deb):
    name=deb[i:i+16].decode(errors='replace').strip(); size=int(deb[i+48:i+58].decode().strip()); data=deb[i+60:i+60+size]
    if name.startswith('data.tar'):
        raw=lzma.decompress(data) if name.endswith('.xz') else gzip.decompress(data) if name.endswith('.gz') else subprocess.run(['zstd','-d','--stdout'],input=data,capture_output=True).stdout if name.endswith('.zst') else data
        tf=tarfile.open(fileobj=io.BytesIO(raw))
        for m in tf.getmembers():
            b=os.path.basename(m.name)
            if m.isreg() and pat in b and 'x86_64-linux-gnu' in m.name: open(os.path.join(outdir,b),'wb').write(tf.extractfile(m).read()); print('  extracted',b)
        break
    i+=60+size+(size&1)
PY
}
fetch(){ d=$1; pkg=$2; pat=$3; fn=$(curl -sS --max-time 60 "$M/$d/" | grep -oE "${pkg}_[0-9][^\"]*_amd64\.deb" | tail -1); [ -f "build/sdl2deb/$fn" ] || curl -sS --max-time 120 "$M/$d/$fn" -o "build/sdl2deb/$fn"; unpack "build/sdl2deb/$fn" "$pat"; }
fetch libx/libxrandr libxrandr2 libXrandr.so
fetch libx/libxcursor libxcursor1 libXcursor.so
fetch libx/libxfixes libxfixes3 libXfixes.so
fetch libx/libxss libxss1 libXss.so
fetch libx/libxkbcommon libxkbcommon0 libxkbcommon.so
fetch a/alsa-lib libasound2 libasound.so
for v in libXrandr.so.2:libXrandr.so.2.2.0 libXcursor.so.1:libXcursor.so.1.0.2 libXfixes.so.3:libXfixes.so.3.1.0 libXss.so.1:libXss.so.1.0.0 libxkbcommon.so.0:libxkbcommon.so.0.13.1 libasound.so.2:libasound.so.2.0.0; do s=${v#*:}; t=${v%:*}; [ -f "$DST/$s" ] && cp "$DST/$s" "$DST/$t" || true; done
gen(){ lib=$1; ver=$2; shift 2; syms=$(llvm-nm -D --undefined-only "$SDL" | grep -oE "($(echo "$@"|tr ' ' '|'))[A-Za-z0-9_]*" | sort -u); [ -z "$syms" ] && { echo "  $lib no syms"; return; }; c=build/sdl2deb/${lib//./_}.c; printf 'void %s(void){}\n' $syms > "$c"; if [ -n "$ver" ]; then mp=build/sdl2deb/${lib//./_}.map; { echo "$ver {"; echo " global:"; for s in $syms; do echo "  $s;"; done; echo " local: *;"; echo "};"; } > "$mp"; clang -target x86_64-unknown-linux-gnu -shared -fPIC -nostdlib -Wl,--version-script="$mp" -Wl,-soname,"$lib" -o "$DST/$lib" "$c"; else clang -target x86_64-unknown-linux-gnu -shared -fPIC -nostdlib -Wl,-soname,"$lib" -o "$DST/$lib" "$c"; fi; echo "  stub $lib ($(echo $syms|wc -w) syms)"; }
gen libpulse.so.0 PULSE_0 pa_
gen libsamplerate.so.0 libsamplerate.so.0.0 src_
gen libdrm.so.2 "" drm
gen libgbm.so.1 "" gbm_
gen libdecor-0.so.0 "" libdecor_ decor_
gen libwayland-cursor.so.0 "" wl_cursor_
gen libwayland-egl.so.1 "" wl_egl_
echo "OK: SDL2 closure staged (real libSDL2/wayland-client/ffi/X-ext/asound + versioned stubs for pulse/samplerate/drm/gbm/decor/wayland-cursor/egl)"
