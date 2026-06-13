# Checklist — v3.189.0: a glibc-dynamic binary renders a GUI window

- [x] Scan: unify the render layer (v3.186) + glibc dynamic linking (v3.187-188) -> a glibc-dynamic binary that renders a window = the shape of every real GUI app
- [x] Guardian council (docs/guardian_councils/guardian_council_glibcgui_v3.189.md) — unanimous: build+run a glibc-dynamic graphics binary, zero kernel risk
- [x] NO kernel edit (loader runs glibc ld-linux; WM/fb present surfaces) -> kernel byte-identical to v3.188
- [x] SOURCED glibc DEV: libc6-dev_2.43-2 .deb (curl + 7z/tar) -> CRT objects Scrt1.o/crti.o/crtn.o + libc.so linker script + libc_nonshared.a; vendored into programs/glibclink (gitignored)
- [x] glibcgui.c: extern decls for open/ioctl/write/nanosleep (real glibc, no headers) + software rasterizer (lerp gradient + over() alpha-composite + disc) + WM ioctls (present 0x41570001 + title 0x4157000D + text 0x41570007); marker via UNBUFFERED write() (glibc fully-buffers stdout on non-TTY -> printf never flushes while parked)
- [x] COMPILE (build.sh, with MSYS2_ARG_CONV_EXCL='*'/MSYS_NO_PATHCONV=1 to stop Git-bash mangling the /lib64 --dynamic-linker path): clang -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -nostdlib Scrt1.o crti.o glibcgui.c crtn.o libc.so.6 libc_nonshared.a --dynamic-linker /lib64/ld-linux-x86-64.so.2 -pie -> a glibc-dynamic PIE (interp /lib64/ld-linux-x86-64.so.2, NEEDED libc.so.6); build_all.sh stages it
- [x] qglibcgui.ps1 (serial, 56062) + qglibcgui_shot.ps1 (screenshot, 56064/56066)
- [x] Build: build_all (compiles+stages glibcgui) + fetch_node (kernel byte-identical to v3.188)
- [x] VERIFIED `linux /glibcgui`: loader -> interp=/lib64/ld-linux-x86-64.so.2 -> glibc ld.so loads libc.so.6 -> glibc startup -> opens /dev/fb0 + software-renders + presents via WM -> `glibcgui-17 glibc-dynamic-binary-renders-a-window ok` (serial) + SCREENSHOT (build/glibcgui.png): a "glibc GUI" window with gradient header, alpha-composited panel, two-tone avatar disc, "glibc render" text
- [x] SCREENSHOT delivered to the maintainer
- [x] NO regression (NO kernel change): qglibcgui + qglibc(gecho) + qgcat + qnode True/True + qguirender all green; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.188.0 -> 3.189.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = OUR glibc graphics client [real glibc binary, our code]; a 3rd-party GUI binary needs more glibc syscalls + display protocol/threads) + pushed origin/master
- [x] memory file updated
