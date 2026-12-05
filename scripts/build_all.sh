#!/usr/bin/env bash
# Build the bootable OS + all guest programs and assemble the EFI boot tree
# under build/efi_boot/ (what both the VM launchers and the USB imager consume).
set -euo pipefail
cd "$(dirname "$0")/.."
echo "[1/3] Building kernel -> BOOTX64.EFI ..."
bash scripts/build_efi.sh
echo "[2/3] Building guest programs (ELF / PE / Mach-O) ..."
( cd programs && OUTDIR=../build bash build.sh >/dev/null 2>&1 && echo "  hello.elf ok" ) || echo "  [WARN] hello.elf build failed"
( cd programs && OUTDIR=../build bash build_win.sh >/dev/null 2>&1 && echo "  hellowin.exe / wincalc.exe ok" ) || echo "  [WARN] win programs build failed"
( cd programs && OUTDIR=../build bash build_mac.sh >/dev/null 2>&1 && echo "  hellomac ok" ) || echo "  [WARN] hellomac build failed"
cp -f programs/*.js build/ 2>/dev/null && echo "  copied JS sources -> build/"
echo "[3/3] Assembling build/efi_boot/ ..."
rm -rf build/efi_boot
mkdir -p build/efi_boot/EFI/BOOT build/efi_boot/EFI/amni/programs
cp -f build/BOOTX64.EFI build/efi_boot/EFI/BOOT/BOOTX64.EFI
cp -f build/BOOTX64.EFI build/efi_boot/EFI/amni/amnicore.efi
mkdir -p build/efi_boot/EFI/amni/skins/amni-os
cp -f packaging/skins/amni-os/*.jpg build/efi_boot/EFI/amni/skins/amni-os/
for f in hello.elf exectest exectest2 selfexe mmaploop accesstest forktest forkcow forkcow3 forkcow3b forkcow3exec forkcow3fb forkcow3win wmclick wmdrag dupwrite wmrealdrag wmtext clockwin wmclose wmmin wmtask wmclickr wmown wmterm wmpipe wmlive wmwrap wmresize wmtitle wmyield wmstream wmcc wmcc2 wmcc3 wmcc5 appwin launcher menuapp desktop deskfocus deskdrag wmls wmsh termsession wmrepl wmrepl2 wmkey wmkbsh wmcat cowfault cowfaultn nodecow noderegions noderealmap noderealcow livecow livecow2 forkcowlazy forkcowlazyn noderealfork forkcow4k fkcov wmdock dockclick docktray dockmax wmbtn wmsnap wmdragsnap wmtiled wmkbd wmbig guirender guiproto glibcgui glibcchat glibcthread xcbprobe xcbraw xcbhand xcbwin wmexec wmtwo ansiout wmansi forkexec forkexec2 forkexec3 forkexec4 forkexec5 forkexec6 forkexec7 forkexec8 forkexec9 forkcow2 coforked sockpairtest unixsock unixsockc ringtest shmtest fbtest inputtest linuxhello linuxhello2 linuxauxv linuxwritev linuxnet linuxsock linuxjit linuxpoll linuxgap linuxudp linuxmmap linuxopen dynhello linuxget hellomusl muslcat muslwrite musltool muslthread muslthreads musldir muslstat musleventfd muslepoll qjs hello.js jstest.js jsasync.js jsfile.js mathmod.js jsmain.js jstool.js util.js store.js app.js jscli.js jsfetch.js jshttps.js jspost.js fetch.js jsname.js jsfetchapi.js jsapi.js jsgh.js jsisrg.js jstel.js jstrust.js jsclaude.js jsuntrust.js jsheartbeat.js jsstream.js jsclaudecli.js hello.txt hellowin.exe wincalc.exe winfile.exe winio2.exe winmsvc.exe winenv.exe wincon2.exe winhello_gui.exe winmsg_gui.exe winpaint_gui.exe winclick_gui.exe winkey_gui.exe win32hi.exe win32gui.exe win32std.exe win32msg.exe win32more.exe winreg.exe winmore.exe winmmap.exe winsock.exe winweb.exe winadvance.exe winstorage.exe winmem.exe winclip.exe winatomic.exe winpix.exe hellomac mmaptest argvtest; do
  [ -f "build/$f" ] && cp -f "build/$f" "build/efi_boot/EFI/amni/programs/$f" && echo "  staged $f"
done
# round 146: WINEPREFIX=/wineprefix (restored round 143, was ALSO a pure manual, unversioned addition from
# some earlier round) points at a directory that was never actually staged -- wine's own prefix-init does
# a stat() on WINEPREFIX before anything else and, finding nothing there at all (not even a creatable empty
# dir), prints "wine: stat /wineprefix : No such file or directory" and exits cleanly (code 1) rather than
# hanging -- this was misread as a livelock-shaped "mmap spin" in round 143's own notes purely because that
# round never looked past the heartbeat markers to the plain-text exit message right after them. Stage an
# empty /wineprefix dir so wine's own wineboot --init can populate it normally on first run, matching how
# a real Linux wine install behaves the first time WINEPREFIX points at a not-yet-initialized directory.
mkdir -p build/efi_boot/EFI/amni/programs/wineprefix
mkdir -p build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32
# round 147: same missing-directory class of bug, one level deeper -- with /wineprefix now staged, wine
# progresses past its own prefix stat + NLS locale loading (those NLS load failures are non-fatal warnings,
# wine continues past them) and reaches wineserver's own socket setup, which needs a REAL /tmp directory to
# create its own /tmp/.wine-<uid>/server-... socket file under -- TEMP=/tmp and TMP=/tmp were set as env
# vars (round 143) but /tmp itself was never staged as an actual directory either, so this failed the same
# way: "wine: stat /tmp/.wine-0/server-1-... : No such file or directory", clean exit code 1.
mkdir -p build/efi_boot/EFI/amni/programs/tmp
# round 149: /tmp existing wasn't enough either -- wine64 does a stat() on wineserver's OWN socket path
# (/tmp/.wine-<uid>/server-<display>-<hash>) BEFORE ever attempting to fork+exec a new wineserver, and
# when that stat itself fails (ENOENT, ordinarily meaning "no server running yet, I should start one"),
# our environment's wine64 build apparently treats it as fatal rather than falling through to a spawn
# attempt -- confirmed by ZERO fork/clone activity in the capture right before the same
# "wine: stat .../server-1-<hash> : No such file or directory" exit(1) recurred even with /tmp staged.
# Staging an empty placeholder at the exact expected path (so the stat succeeds, and the SUBSEQUENT
# connect() attempt is what triggers spawn-a-new-server logic instead) let a boot test progress from a
# clean immediate exit all the way to interpreter generation 3 (previously reached only via the lighter,
# non-official rebuild workflow) -- confirmed via CURSE-PATCH2/MODSCAN-PATCH firing and hellowin.exe/
# win-out markers appearing where none had before. The hash suffix (765dd042) was empirically IDENTICAL
# across multiple separate fresh boots in this session (this OS's own allocation order is deterministic),
# but is not derived from anything guaranteed stable in principle -- if a future kernel/env change ever
# shifts it, this exact filename will stop matching and the SAME clean stat-fails-exit-1 behavior will
# return; if that happens, capture a fresh boot test and update the hash here (or find and fix wine64's
# own missing spawn-on-ENOENT fallback properly, which would remove this dependency on a magic filename).
mkdir -p "build/efi_boot/EFI/amni/programs/tmp/.wine-0"
: > "build/efi_boot/EFI/amni/programs/tmp/.wine-0/server-1-765dd042"
# stage /etc/resolv.conf + /etc/hosts for guest getaddrinfo (guest path /etc/X maps to \EFI\amni\programs\etc\X)
mkdir -p build/efi_boot/EFI/amni/programs/etc
printf 'nameserver 10.0.2.3\n' > build/efi_boot/EFI/amni/programs/etc/resolv.conf
printf '127.0.0.1 localhost\n10.0.2.15 amni-core\n' > build/efi_boot/EFI/amni/programs/etc/hosts
grep -q '^DISPLAY=' build/efi_boot/EFI/amni/programs/etc/amni_env 2>/dev/null || printf 'DISPLAY=:0\n' >> build/efi_boot/EFI/amni/programs/etc/amni_env
# round 138b: ALL of these (AMNIENV/SSL_CERT_FILE/HOME/WINE*) were found to be pure manual, unversioned
# edits to this gitignored build artifact -- no script in this repo (including fetch_node.sh, which only
# ever wrote AMNIENV/ANTHROPIC_API_KEY/SSL_CERT_FILE/NODE_EXTRA_CA_CERTS, and fetch_wine.sh, which only
# stages binaries, never touches amni_env) was ever the source. Proven the hard way: running `bash
# scripts/build_all.sh` alone (its own "rm -rf build/efi_boot" wipes everything, by design -- see fetch_wine.sh's
# own header, which documents it must run AFTER this script) silently destroyed every one of these except
# DISPLAY/WINEDEBUG (the only two previously made idempotent-durable here) -- wine would very likely fail to
# even initialize without WINEPREFIX/WINEARCH/WINESERVER/WINELOADER. Each is now appended idempotently
# (only if not already set, so a user's own custom value is never clobbered) so a truly fresh checkout +
# build_all.sh + fetch_wine.sh reproduces the FULL working environment, not just the two pieces that
# happened to matter for the v3.637/v3.638 wine-livelock fixes specifically.
_amni_env_default() { grep -q "^$1=" build/efi_boot/EFI/amni/programs/etc/amni_env 2>/dev/null || printf '%s=%s\n' "$1" "$2" >> build/efi_boot/EFI/amni/programs/etc/amni_env; }
_amni_env_default AMNIENV envpass17
_amni_env_default SSL_CERT_FILE /etc/ca.pem
_amni_env_default HOME /
_amni_env_default WINEPREFIX /wineprefix
_amni_env_default WINEDLLOVERRIDES 'mscoree,mshtml='
_amni_env_default TEMP /tmp
_amni_env_default TMP /tmp
_amni_env_default WINEARCH win64
_amni_env_default WINELOADERNOEXEC 1
_amni_env_default WINESERVER /usr/bin/wineserver
_amni_env_default WINELOADER /usr/bin/wine64
if [ -f build/efi_boot/EFI/amni/programs/etc/amni_env ]; then
  grep -v '^WINEDEBUG=' build/efi_boot/EFI/amni/programs/etc/amni_env > build/efi_boot/EFI/amni/programs/etc/amni_env.tmp
  printf 'WINEDEBUG=-all\n' >> build/efi_boot/EFI/amni/programs/etc/amni_env.tmp
  mv build/efi_boot/EFI/amni/programs/etc/amni_env.tmp build/efi_boot/EFI/amni/programs/etc/amni_env
fi
# round 138: WINEDEBUG=+loaddll,+module (however it originally got into this file -- no script in this
# repo was ever found to set it, so it must have been a manual, unversioned edit to this gitignored
# build artifact at some point) drives wine's debug-trace module lookup, which falls back to a brute-force
# backward PE/COFF-header scan (byte disassembly + live register sampling both confirm this exact mechanism,
# see docs/wine_investigation_status.md) with NO reasonable lower bound -- its only exit conditions are
# finding a header or its scan pointer reaching exactly 0 from a >1TB start, at a 4-byte stride (~4e11
# iterations). Forcing WINEDEBUG=-all here (unconditionally, stripping any prior value) makes the fix
# durable/reproducible from a fresh checkout instead of depending on an unversioned build-artifact edit.
echo "  staged etc/resolv.conf + etc/hosts (guest /etc for getaddrinfo)"
printf 'echo SH_START
for i in a b c; do echo LOOP_$i; done
echo PIPED | cat
echo SH_DONE
' > build/efi_boot/EFI/amni/programs/script.sh; printf 'echo HELLO_FROM_SH
' > build/efi_boot/EFI/amni/programs/trivial.sh; echo "  staged script.sh fixture (busybox sh test)"
printf 'MMAP-FILE-OK-17\n' > build/efi_boot/EFI/amni/programs/mmaptest.txt
echo "  staged mmaptest.txt (file-backed mmap probe fixture)"
# stage i386 Steam home tree (guest /home -> \EFI\amni\programs\home) so the real Steam bootstrap can set up + write its config/registry on the writable FAT FS
mkdir -p build/efi_boot/EFI/amni/programs/home/.steam build/efi_boot/EFI/amni/programs/home/Steam build/efi_boot/EFI/amni/programs/home/steam/logs
echo "  staged home/.steam + home/Steam (i386 Steam home tree)"
# stage the real musl ld.so/libc (Alpine 1.2.5) at guest /lib/ for dynamic-linking (guest /lib/X -> \EFI\amni\programs\lib\X)
if [ -f programs/rootfs/lib/ld-musl-x86_64.so.1 ]; then
  mkdir -p build/efi_boot/EFI/amni/programs/lib
  cp -f programs/rootfs/lib/ld-musl-x86_64.so.1 build/efi_boot/EFI/amni/programs/lib/ld-musl-x86_64.so.1
  echo "  staged lib/ld-musl-x86_64.so.1 (real musl interpreter for dynamic ELFs)"
fi
if [ -f programs/rootfs/bin/busybox ]; then
  mkdir -p build/efi_boot/EFI/amni/programs/bin
  cp -f programs/rootfs/bin/busybox build/efi_boot/EFI/amni/programs/bin/busybox
  echo "  staged bin/busybox (real stock Alpine busybox, dynamic musl ELF)"
fi
if [ -f programs/rootfs/lib64/ld-linux-x86-64.so.2 ]; then
  mkdir -p build/efi_boot/EFI/amni/programs/lib64 build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu build/efi_boot/EFI/amni/programs/bin
  cp -f programs/rootfs/lib64/ld-linux-x86-64.so.2 build/efi_boot/EFI/amni/programs/lib64/ld-linux-x86-64.so.2
  cp -f programs/rootfs/lib/x86_64-linux-gnu/libc.so.6 build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/libc.so.6
  cp -f programs/rootfs/lib64/ld-linux-x86-64.so.2 build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/ld-linux-x86-64.so.2
  cp -f programs/rootfs/lib/x86_64-linux-gnu/libc.so.6 build/efi_boot/EFI/amni/programs/lib64/libc.so.6
  [ -f programs/rootfs/bin/gecho ] && cp -f programs/rootfs/bin/gecho build/efi_boot/EFI/amni/programs/gecho
  [ -f programs/rootfs/bin/gcat ] && cp -f programs/rootfs/bin/gcat build/efi_boot/EFI/amni/programs/gcat
  [ -f programs/rootfs/bin/gls ] && cp -f programs/rootfs/bin/gls build/efi_boot/EFI/amni/programs/gls
  for L in libcap.so.2 libselinux.so.1 libpcre2-8.so.0 libxcb.so.1 libXau.so.6 libXdmcp.so.6 libX11.so.6 libX11-xcb.so.1 libXext.so.6 libXi.so.6 libXmu.so.6 libXrender.so.1 libXt.so.6 libSM.so.6 libICE.so.6 libxcb-damage.so.0 libxcb-xfixes.so.0 libxcb-present.so.0 libxcb-shape.so.0 libbsd.so.0 libmd.so.0 libuuid.so.1 libm.so.6 libdl.so.2 libpthread.so.0 librt.so.1; do [ -f programs/rootfs/lib/x86_64-linux-gnu/$L ] && cp -f programs/rootfs/lib/x86_64-linux-gnu/$L build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/$L; done
  for L in libXaw.so.7 libXpm.so.4; do [ -f programs/rootfs/lib/x86_64-linux-gnu/$L ] && cp -f programs/rootfs/lib/x86_64-linux-gnu/$L build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/$L; done
  for rb in xeyes oclock xwininfo xprop ico xcalc sopwith toppler; do [ -f programs/rootfs/bin/$rb ] && cp -f programs/rootfs/bin/$rb build/efi_boot/EFI/amni/programs/$rb && echo "  staged real $rb (Debian X11/SDL2 binary)"; done
  if [ -d programs/rootfs/app-defaults ]; then mkdir -p build/efi_boot/EFI/amni/programs/etc/X11/app-defaults build/efi_boot/EFI/amni/programs/usr/share/X11/app-defaults; cp -f programs/rootfs/app-defaults/* build/efi_boot/EFI/amni/programs/etc/X11/app-defaults/ 2>/dev/null; cp -f programs/rootfs/app-defaults/* build/efi_boot/EFI/amni/programs/usr/share/X11/app-defaults/ 2>/dev/null; echo "  staged X11 app-defaults"; fi
  [ -f programs/rootfs/lib/x86_64-linux-gnu/libxkbfile.so.1 ] && cp -f programs/rootfs/lib/x86_64-linux-gnu/libxkbfile.so.1 build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/libxkbfile.so.1
  for GL in libOSMesa.so.8 libglapi.so.0 libLLVM-15.so.1 libz3.so.4 libxml2.so.2 libicudata.so.72 libicuuc.so.72 libicui18n.so.72 liblzma.so.5 libedit.so.2 libtinfo.so.6 libffi.so.8 libz.so.1 libzstd.so.1 libgcc_s.so.1 libstdc++.so.6 libbsd.so.0 libmd.so.0; do [ -f programs/rootfs/lib/x86_64-linux-gnu/$GL ] && cp -f programs/rootfs/lib/x86_64-linux-gnu/$GL build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/$GL; done
  [ -f programs/rootfs/bin/osmtri ] && cp -f programs/rootfs/bin/osmtri build/efi_boot/EFI/amni/programs/osmtri
  [ -f programs/rootfs/bin/osmcube ] && cp -f programs/rootfs/bin/osmcube build/efi_boot/EFI/amni/programs/osmcube
  for EG in libEGL.so.1 libEGL_mesa.so.0 libGLdispatch.so.0 libgbm.so.1 libdrm.so.2 libdrm_amdgpu.so.1 libdrm_intel.so.1 libdrm_nouveau.so.2 libdrm_radeon.so.1 libexpat.so.1 libwayland-client.so.0 libwayland-server.so.0 libxcb-dri2.so.0 libxcb-dri3.so.0 libxcb-randr.so.0 libxcb-sync.so.1 libxshmfence.so.1 libelf.so.1 libvulkan.so.1 libsensors.so.5 libpciaccess.so.0; do [ -f programs/rootfs/lib/x86_64-linux-gnu/$EG ] && cp -f programs/rootfs/lib/x86_64-linux-gnu/$EG build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/$EG; done
  if [ -f programs/rootfs/usr/lib/x86_64-linux-gnu/dri/swrast_dri.so ]; then mkdir -p build/efi_boot/EFI/amni/programs/usr/lib/x86_64-linux-gnu/dri build/efi_boot/EFI/amni/programs/usr/lib/dri build/efi_boot/EFI/amni/programs/usr/share/glvnd/egl_vendor.d; cp -f programs/rootfs/usr/lib/x86_64-linux-gnu/dri/swrast_dri.so build/efi_boot/EFI/amni/programs/usr/lib/x86_64-linux-gnu/dri/swrast_dri.so; cp -f programs/rootfs/usr/lib/x86_64-linux-gnu/dri/swrast_dri.so build/efi_boot/EFI/amni/programs/usr/lib/dri/swrast_dri.so; cp -f programs/rootfs/usr/share/glvnd/egl_vendor.d/50_mesa.json build/efi_boot/EFI/amni/programs/usr/share/glvnd/egl_vendor.d/50_mesa.json; fi
  [ -f programs/rootfs/bin/eglprobe ] && cp -f programs/rootfs/bin/eglprobe build/efi_boot/EFI/amni/programs/eglprobe
  [ -f programs/rootfs/bin/egltri ] && cp -f programs/rootfs/bin/egltri build/efi_boot/EFI/amni/programs/egltri
  [ -f programs/rootfs/lib/x86_64-linux-gnu/libGLESv2.so.2 ] && cp -f programs/rootfs/lib/x86_64-linux-gnu/libGLESv2.so.2 build/efi_boot/EFI/amni/programs/lib/x86_64-linux-gnu/libGLESv2.so.2
  [ -f programs/rootfs/bin/egcube ] && cp -f programs/rootfs/bin/egcube build/efi_boot/EFI/amni/programs/egcube
  for RG in eglinfo es2tri; do [ -f programs/rootfs/bin/$RG ] && cp -f programs/rootfs/bin/$RG build/efi_boot/EFI/amni/programs/$RG && echo "  staged real $RG (Mesa demo)"; done
  echo "  staged glibc: lib64/ld-linux-x86-64.so.2 + lib/x86_64-linux-gnu/libc.so.6 + gecho/gcat/gls (real glibc-dynamic ELFs)"
fi
# default first-boot demo: run one program of each family (edit/delete on the USB to taste)
printf '# Amni-Core startup script: run/wine/mac <file> from \\EFI\\amni\\programs\\\nrun hello.elf\nwine hellowin.exe\nmac hellomac\n' > build/efi_boot/EFI/amni/autorun.txt
echo "  staged autorun.txt (first-boot demo)"
# r284: stage wineboot into prefix C: when wine tree already present (fetch_wine after build_all; re-run safe)
if [ -f build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/wineboot.exe ]; then
  mkdir -p build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32
  cp -f build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/wineboot.exe build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32/wineboot.exe
  echo "  staged wineboot.exe into wineprefix/drive_c/windows/system32"
fi
echo "OK: build/efi_boot/ ready"
echo "  \\EFI\\BOOT\\BOOTX64.EFI  $(stat -c%s build/efi_boot/EFI/BOOT/BOOTX64.EFI) bytes"
ls -1 build/efi_boot/EFI/amni/programs/ | sed 's/^/  program: /'
