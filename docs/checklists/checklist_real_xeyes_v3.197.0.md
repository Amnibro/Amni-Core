# Checklist — Real xeyes (unmodified Linux GUI binary) runs on Amni-Core (v3.197.0)

Method correction (the maintainer): stop testing with self-written harnesses; run REAL prebuilt binaries and error-log the gaps (node-arc).

- [x] Fetch real Debian xeyes (x11-apps) + read its DT_NEEDED (13 direct libs)
- [x] Run xeyes nothing-vendored -> log: "libXi.so.6 missing", exit 127, ENOSYS none (loader works)
- [x] Vendor X11 client lib closure: libXi/libXext/libXrender/libXmu/libXt/libX11/libX11-xcb/libSM/libICE/libxcb-{damage,xfixes,present,shape}/libbsd/libmd
- [x] Run -> "libm.so.6 missing" -> vendor glibc libm/libdl/libpthread/librt (from libc6 2.36, matching our libc.so.6)
- [x] Run -> "libuuid.so.1 missing" -> vendor libuuid (util-linux)
- [x] Run -> "Error: Can't open display:" (DISPLAY unset) -> xeyes's OWN app error; full closure loaded + real libX11 ran
- [x] Stage DISPLAY=:0 in /etc/amni_env -> Run -> "Error: Can't open display: :0" = real socket-connect attempt, no server (identical to real Linux w/o X server). ENOSYS: only 334 (rseq)
- [x] scripts/fetch_xlibs.sh (reproduce the vendoring); build_all.sh stages the X libs + xeyes + DISPLAY=:0
- [x] No kernel change (xeyes runs on the existing loader + syscall ABI). changelog + master checklist + memory; commit v3.197.0
- [ ] NEXT: a real X server (concurrent process) xeyes/real clients connect to; start with a simpler real X client than xeyes (xeyes wants XRender)
