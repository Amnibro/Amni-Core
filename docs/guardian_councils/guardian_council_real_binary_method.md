# Guardian Council — Run REAL binaries, log the gaps (method correction), v3.197.0

**the maintainer's correction (2026-06-14):** "why are you testing this with weird little drawable windows and not just error logging what happens when you try to run real programs?" — RIGHT. xcbhand/xcbwin had us writing BOTH the client harness AND the X server in one process = grading our own homework. The proven method (the node arc) is: take a REAL unmodified binary, run it, read the ENOSYS/missing-.so log, fill the gap, repeat.

## Guardians
- **Architect:** Drive every GUI rung with a real prebuilt binary (xeyes, then simpler/other real clients). The run log is the spec. Our own X server is only legitimate as the thing REAL clients connect to — never as the thing under test.
- **Sentinel:** Vendoring real .so closures is gitignored bulk; reproduce via scripts/fetch_xlibs.sh (node-arc: run, read the missing .so, add it). No bootability risk (no kernel change to run xeyes — it loaded on existing loader/ABI).
- **Scholar:** The log is honest signal: xeyes failed libXi.so.6 → libm.so.6 → libuuid.so.1 → "Can't open display: :0". Each is a precise, real gap. "Run real software" literally means resolving the real dependency closure — analysis kept mis-estimating it (e.g. libSDL2's true DT_NEEDED is 18 hard libs, not glibc-only).
- **Engineer:** xeyes now loads its full ~20-lib closure and runs real libX11 to XOpenDisplay(":0"), failing only at the socket connect (no X server) — identical to real Linux with no server. ENOSYS hit: only 334 (rseq, non-fatal).
- **Pathfinder:** Real GUI binaries EXECUTE on Amni-Core. The remaining gap is a real X server they connect to. The xcbwin server logic is the seed; grow it into a real standalone/forked server and drive it with real clients (start simpler than xeyes — xeyes wants XRender for its anti-aliased eyes).

## Verdict
Adopt the real-binary method as the default for all GUI/exe work. Vendor real .so closures via fetch_xlibs.sh; run real binaries; log + fix gaps. Next: a real X server (concurrent process) that real X clients connect to.
