# MASTER CHECKLIST — Native GUI apps running for real on Amni-Core

**Goal:** unmodified Linux GUI binaries — a real browser, Electron (Claude Desktop = Node + Chromium), Steam — run on Amni-Core and render to the GOP framebuffer with working input, exactly as they would on Linux.

**The principle (the maintainer, 2026-06-13):** *Run it, don't redraw it.* We are a binary-compatibility layer (WSL1/Wine model): native CPU executes the real code, we service its syscalls and speak the real protocols it already talks. We do **not** reimplement apps or hand-draw look-alike UIs. A demo that paints "a Claude-shaped window" is theater; a real binary that connects to us and renders itself is the win.

**Honest reality check (where we actually are, 2026-06-13):**
- ✅ REAL: `node` (huge unmodified musl binary) runs on our Linux syscall ABI; real Claude Code CLI prints its version; real Debian glibc `echo`/`cat`/`ls` run (multi-lib dynamic linking proven); TCP/UDP/DNS/TLS reach the real internet (node hit api.anthropic.com).
- ⚠️ THEATER (to retire): `glibcchat`/`glibcgui`/`guirender` draw OUR approximation of a UI. They proved real *capabilities* (glibc dynamic binary can software-render via the WM) but the app *shape* was cosmetic. `guiproto` is a real display-server *mechanism* but speaks an **invented** wire format only our own client uses — a real app speaks X11/Wayland, so this must graduate to a real protocol or it stays theater.
- ❌ MISSING (the real gates): real threads, real multiprocess, a real display protocol (X11/Wayland), a software GL stack, the full library + service userland.

---

## LAYER 1 — Process/runtime substrate (the kernel-side ABI)
- [~] **THREADING (THE gate).** ✅ COOPERATIVE done (v3.192.0): correct futex (WAIT value-check + uaddr-keyed WAKE on the green-thread scheduler) — real musl `pthread_create`+mutex+`join` VERIFIED (`muslthread` g_val=153; `muslthreads` 3 threads+mutex counter=102), cow2/boot still green. This serviced the thread-startup/join handshake that deadlocked. ⏳ REMAINING: true timer **preemption** for spin-heavy / genuinely-parallel threads — adapt the proven substrate PIT-IRQ0 scheduler (`amni_sub_start_preempt`) to preempt Linux green-threads. Plus glibc-pthread parity (cond requeue) + robust list. Chromium-class (dozens of truly-parallel threads) needs the preemption rung.
- [ ] **Multiprocess fork+exec of real children.** Chromium is multi-process (zygote → renderer/GPU/utility); Electron spawns renderers; Steam spawns helpers. Need real separate-address-space `fork`+`execve` (cow2 is the crown jewel here) where children survive, run concurrently, and IPC back to the parent. Today: vfork-default + cow2 partial.
- [ ] **Signals (real delivery).** SIGCHLD (reap children), SIGSEGV/SIGBUS handlers (apps install them — JITs, crash handlers), SIGPIPE, SIGTERM, sigaction/sigprocmask/sigaltstack/rt_sigreturn. Partial today.
- [ ] **Poll/epoll at scale.** Event loops (libuv, GLib, Chromium MessagePump) poll many fds with edge/level + timeouts. epoll_create/ctl/wait, eventfd, timerfd, pipe2. Partial.
- [ ] **Shared memory.** `memfd_create`, `shm_open`, `mmap(MAP_SHARED)` across processes — graphics buffers + IPC payloads (Wayland wl_shm, X MIT-SHM, Chromium shared bitmaps). shm partial; cross-process sharing needs the multiprocess layer.
- [ ] **Clocks/timers.** clock_gettime(MONOTONIC/REALTIME), nanosleep, timerfd, clock_nanosleep. Mostly present; audit coverage.
- [ ] **Misc thread/TLS.** arch_prctl, set_tid_address, set_robust_list, rseq, gettid, sched_yield/getaffinity. Partial.
- [ ] **Syscall-surface discipline.** Keep the node-arc rule: run the real binary, read the `ENOSYS syscalls: N` report, implement only what's genuinely needed — NEVER make a failure-signal syscall succeed (the v3.181 TTY trap).

## LAYER 2 — Userland libraries (the .so ecosystem)
- [ ] **Core C++ runtime.** libstdc++, libgcc_s, libm, libpthread (folded into glibc) present + loadable. (glibc + ld-linux proven; add the rest.)
- [ ] **A real rootfs of vendored libs** (gitignored), staged like programs/rootfs. Real GUI apps load 50–150 shared objects; our ld-linux must resolve+relocate+run them all (multi-lib proven at 4; scale up).
- [~] **Windowing client libs.** X11 path: libX11, libxcb, libXext, libXrender, libxkbcommon. Wayland path: libwayland-client, libxkbcommon, libdecor. ✅ real `libxcb.so.1`+`libXau.so.6`+`libXdmcp.so.6` vendored + LOAD+RUN verified via ld-linux (v3.194.0, `xcbprobe`); libxcb reaches a no-error X11 connection (`xcb_connect_to_fd` error=0). ⏳ add libX11/libXext/libxkbcommon; finish the `xcb_connect` setup-roots parse.
- [ ] **Graphics libs.** libGL/libEGL/libgbm/libdrm (+ Mesa software driver) OR the app's bundled GL (Chromium SwiftShader).
- [ ] **Text/font libs.** fontconfig, freetype, harfbuzz + actual font files under /usr/share/fonts (apps render boxes/abort without fonts).
- [ ] **Image/codec libs.** zlib, libpng, libjpeg, libwebp, etc. (usually bundled, but some dlopen system copies).
- [ ] **System libs.** libdbus, libudev/libsystemd, libnss (Chromium), libffi, libexpat, ICU. Audit per target app.

## LAYER 3 — Display protocol (retire the theater; speak a REAL one)
- [ ] **DECISION: X11 vs Wayland** (see Decisions below). Recommendation: **X11 first** (broadest compat, software-friendly via MIT-SHM PutImage; Steam needs it; Chromium/Electron support it via Ozone-X11), Wayland later.
- [~] **Implement a real server speaking the wire protocol over the standard socket** (X11: `/tmp/.X11-unix/X0`, `DISPLAY=:0`; Wayland: `$XDG_RUNTIME_DIR/wayland-0`, `WAYLAND_DISPLAY`). This is where `guiproto` graduates: same WM/compositor back end, but the *front* talks the protocol real clients already speak. ✅ TRANSPORT done (v3.193.0): named AF_UNIX `socket`/`bind`/`listen`/`connect`/`accept` by pathname VERIFIED (`unixsock` loopback + `unixsockc` two-procs-by-name) — a client can now rendezvous with a server by socket path. ⏳ REMAINING: the X11 wire handshake (connection setup reply) + core requests on top of this transport.
- [ ] **X11 minimum viable core:** connection setup/auth (can be cookieless), CreateWindow/MapWindow/ConfigureWindow, CreateGC, PutImage + ShmPutImage (MIT-SHM) for fast pixel upload, CopyArea, Expose events, atoms/properties (WM_NAME, WM_PROTOCOLS, WM_DELETE_WINDOW), basic selections/clipboard, and the input events (KeyPress/Release, ButtonPress/Release, MotionNotify, Enter/Leave, FocusIn/Out). Map each top-level client window → a WM window → GOP framebuffer.
- [ ] **Wayland minimum (if chosen):** wl_display/registry, wl_compositor + wl_surface, wl_shm + wl_shm_pool (shared-memory buffers), xdg_wm_base/xdg_surface/xdg_toplevel (window roles), wl_seat + wl_keyboard/wl_pointer, frame callbacks. (Clients beyond shm need EGL/GL → Layer 4.)
- [ ] **Compositor integration.** Reuse efi_wm_present/compositing/dock/snap/focus; surfaces become real windows; damage/repaint loop; multiple clients.

## LAYER 4 — Graphics / GL stack (heaviest; software path, GPU parked)
- [ ] **DECISION: software GL provider** — Mesa **llvmpipe/softpipe** (general X11/GL apps) and/or Chromium's bundled **SwiftShader** (CPU GL/Vulkan; Electron ships it).
- [ ] **EGL platform for software.** Surfaceless EGL or the X11/gbm platform → render into a buffer → blit to our framebuffer. Decide path per app.
- [ ] **Chromium GPU strategy.** Run with software compositing / `--use-gl=swiftshader` or `--use-gl=angle --use-angle=swiftshader`; possibly `--disable-gpu` + software raster. Validate which flag set actually renders.
- [ ] **GPU acceleration (PARKED).** Real Vulkan/GL on real silicon is the OS's long-term GPU-native arc — not required to first-render; software path proves it, GPU makes it fast later.

## LAYER 5 — Input
- [ ] **Wire evdev/PS2 → the protocol's event stream.** We have raw input + WM input; need correct keycodes → keysyms via xkb keymap (libxkbcommon), pointer motion/buttons/scroll, focus tracking, modifiers, repeat. Deliver as X11/Wayland input events to the focused client.

## LAYER 6 — System services & environment apps expect
- [ ] **/dev, /proc, /sys coverage:** /dev/null, /dev/zero, /dev/urandom, /dev/shm, /dev/dri/card0 (DRM, if GL), /dev/input/*, /proc/self/*, /proc/cpuinfo, /proc/meminfo. Partial — extend as apps probe.
- [ ] **D-Bus.** Electron/Chromium/GTK/Steam probe a session bus. Either run a minimal D-Bus daemon or set env to skip; verify the app tolerates absence. (Named-socket transport for the bus path now exists — v3.193.0.)
- [ ] **Environment + XDG dirs.** DISPLAY/WAYLAND_DISPLAY, XDG_RUNTIME_DIR, HOME, XDG_CONFIG/CACHE/DATA, TMPDIR, fontconfig cache dir; create the dirs writable.
- [ ] **Audio (optional for first render).** ALSA/Pulse libs + a null sink or /dev/snd stub so the app doesn't hard-fail; real audio later.
- [ ] **Writable filesystem paths.** Profile/cache/config dirs the app writes (openat O_CREAT, mkdir, rename, unlink, getdents64, file mmap). FS layer partial — audit.

## LAYER 7 — Networking (already strong)
- [x] TCP/UDP/DNS/TLS proven end-to-end (node → api.anthropic.com, CA-validated). Audit epoll-with-many-sockets + IPv6/edge cases as real apps stress it.

---

## BRING-UP LADDER (ordered milestones — work top-down)
1. [x] **Real X11 hello. DONE (v3.196.0).** A real unmodified libxcb client connects, CreateWindow/CreateGC/MapWindow/PolyFillRectangle, gets an Expose, and paints a window VISIBLE on the GOP framebuffer (build/xcbwin_client.png). Handshake (v3.195) + request loop + WM-ioctl rendering. ⏳ follow-ups: keyboard/mouse → X11 input events to the client; the post-map PolyFillRectangle round-trip composite (cooperative-scheduler timing refinement).
2. [ ] **Real toolkit app over X11.** An SDL2 or GTK app (many more libs, real widget toolkit) renders + responds.
3. [~] **Threading crown jewel.** ✅ Cooperative threads land (v3.192.0) — real musl pthreads+mutex+join verified. ⏳ Preemption rung remains for Chromium-class truly-parallel threads.
4. [ ] **Multiprocess + shm IPC.** Real fork+exec children + shared-memory buffers (Chromium process model).
5. [ ] **Software GL.** llvmpipe or SwiftShader wired to EGL → framebuffer; a GL app (e.g. glxgears-class) renders.
6. [ ] **A real browser renders a page** (single-process or with 3–5 above).
7. [ ] **Electron app (Claude Desktop).** Node main process (mostly proven) + Chromium renderer + window → the actual product on screen.
8. [ ] **Steam.** X11 + its runtime + large lib set + multiprocess; the gaming pillar.

## DECISIONS TO LOCK (ask the maintainer / pick deliberately)
- [ ] **X11 vs Wayland first.** Lean X11 (compat breadth, software-render-friendly, Steam needs it). Revisit Wayland once X11 proves the model.
- [ ] **Software GL provider.** Mesa llvmpipe (general) vs SwiftShader (Chromium-bundled). May need both for different apps.
- [ ] **First real target app for the ladder rung 1** (xeyes vs xclock vs a hand-written xcb client we compile — smallest real X11 client).
- [ ] **Vendoring strategy** for the large lib/rootfs set (keep gitignored, staged by build_all.sh; document sources like the glibc recipe).

## METHOD (the maintainer, 2026-06-14): RUN REAL BINARIES, LOG THE GAPS
- Drive every rung with a REAL prebuilt unmodified binary; run it, read the missing-.so / ENOSYS log, fill the gap, repeat (node-arc). NEVER test by writing both the client AND the server (that's grading our own homework — the xcbhand/xcbwin trap).
- ✅ PROVEN (v3.197.0): real Debian `xeyes` (~20-lib X11 GUI binary) executes on Amni-Core — loads its full closure, runs real libX11 to XOpenDisplay, attempts the real X-socket connect (fails only: no server listening, exactly like real Linux w/o X). Vendor closures via scripts/fetch_xlibs.sh.
- Remaining for a real GUI app on screen: a REAL X server (concurrent process) that real clients connect to. Our own server is only legit as the thing real clients talk to.

## ANTI-DRIFT RULES (so I don't redraw the GUI again)
- A rung only counts if a **real, unmodified third-party binary** does something, OR it closes a **real syscall/protocol/lib gap** that such a binary needs. Drawing our own UI is NOT a rung.
- `guiproto`'s invented protocol is a dead end unless it becomes a real X11/Wayland server — prioritize that graduation over more bespoke-protocol features.
- Threading and multiprocess are the real gates for the big three — don't fill time around them with cosmetic demos; either advance them (carefully, human-overseen) or advance a real binary that doesn't yet need them (the X11 ladder rung 1).
- Keep PROTECT-BOOTABILITY + the crown-jewel cautions intact; honesty over optics; never fake a verified result.
