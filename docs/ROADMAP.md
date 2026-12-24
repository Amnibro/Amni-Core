# Amni-Core — Guiding Principles & Roadmap

## Guiding Principles (apply to every decision)
1. **GPU-native, async-everywhere.** Amni-Core is GPU-*native*: prefer GPU/parallel/vectorized execution **basically everywhere it can be**, and **avoid serialization and synchronous traps** wherever feasible. Synchronous, single-threaded bottlenecks are the enemy. This is a *core identity* principle — it informs the architecture, not just perf tuning. (Deliberate full GPU-acceleration pass is sequenced *after* the functional-OS milestones below — the maintainer, 2026-06-08.)
2. **Click-first / GUI-first.** Double-click and it works. No command line for routine things. The CLI is a power tool, not the primary interface.
3. **Real, not stubbed.** Every iteration adds genuine, host-verified capability. Never bulk-generate stub files to inflate counts (the purged DeFi `_gw` lesson).
4. **Privacy-forward, post-legacy, lightweight/fast** (the example.com/amni-core spec): quantum-safe crypto, no telemetry, beats the big-three on weight + speed + ease.
5. **The Creed — septidecimal-deep, prime, light.** Base-17 (septidecimal) is the signature numeral/identity — bake it as deep as it can go (versions, IDs, displays, the Amni+ language, GF17 substrate); 17 is prime, and that matters. No **"daemon"** anywhere (background services are **"guardians"**). Avoid the number **6** in chosen/identity values (the version is `v0.17.0`, not `v0.6.6`); factual external numbers we don't choose (real PCI hardware IDs) are exempt. Light over evil; build something *prime* and *whole*. A coherent soul is a feature.
6. **Honest scope.** No fairy dust — name the multi-year arcs (full Wine, every-language runtimes, GPU browser) plainly; deliver real, verified steps toward them.

## Phase A — Functional OS (current focus, drive to completion first)
- ✅ Boots off USB (UEFI app); GOP graphics; stable main loop
- ✅ Input: USB boot-mouse driver (clicks + motion); keyboard; two-way serial console
- ✅ Beautiful UI: themes (Win11 / NixOS), rounded corners, Segoe UI + Cascadia Mono fonts, procedural + (next) real wallpapers, 3 cursors, left/centered taskbar
- ✅ Filesystem (read/write/persist on USB)
- ✅ **Native execution of real programs:** ELF/PE/Mach-O. Real Windows `.exe`s run (`kernel32` imports bound) and do **real file I/O** on the FS (v2.14.0).
- ✅ **Web access:** real DNS→TCP→HTTP fetch of real sites by hostname (v2.13.0)
- ✅ **Built-in IDE + language:** Amni Studio + AmniScript interpreter (write code, click Run, no toolchain)
- ✅ **Windows programs in real desktop windows (2026-12-24):** 64-bit and 32-bit GUI programs run beside the desktop on a cooperative kernel thread (`start <program>` in the terminal). Each window has its own surface, title bar, taskbar entry, minimize, maximize, move and close. Buttons, checkboxes, edit boxes, labels, timers, mouse capture, GDI pens, brushes and text, and message boxes work. A second click on close ends a program that stopped listening. Test guests: `winctl_gui.he`, `winstuck_gui.he` and `wincb.he`, each built for 64-bit and 32-bit.
- ⏳ **In progress / next:**
  - Wine growth → more kernel32 + a minimal CRT (run standard real console `.exe`s). Open: guest threads that run at the same time (`CreateThread` runs the worker to completion inside the call today), more than one Windows GUI program at once, fixed-base 32-bit images without relocations. North star: amni-browse (Servo/Rust — runs natively today; full in-wine support is a months-to-year climb).
  - **Win32 (32-bit / i386) PE support** — running: PE32 console and GUI programs execute in a compatibility-mode segment; each import goes through a small stdcall thunk into the 64-bit Win32 layer, and WndProc calls go back into the guest through a 64→32 callback path. Stack cleanup sizes come from a generated table (`include/amni_core/win32_stdcall.h`, source `tools/stdcall32/gen.gold`; rebuild `gen.he` with `hcn` and run it from the repo root). Decorated imports (`_Name@N`) are accepted too. **Still open:** `CreateThread` and timer/sort callbacks for 32-bit guests, launching 32-bit programs on the GUI thread, fixed-base images without relocations, varargs with 64-bit or floating-point arguments.
  - **Amni+** polyglot orchestrator: language-tagged blocks; AmniScript local, other langs dispatched to runners over the network.
  - **HTTPS/TLS** over the live socket (reach the modern web).
  - **GUI-first polish:** Settings pickers (bg/cursor), Files double-click to open/run (file associations), load/save in Studio.

## Phase B — The GPU-acceleration pass (after Phase A is fully functional)
Once the OS is fully functional (browser, exes, beautiful UI, click-first), do a deliberate sweep to make it GPU-accelerated everywhere it can be and to kill synchronous/serialized hot paths:
- Compositor / window rendering, wallpaper, font rasterization → GPU.
- Async I/O & event pipelines instead of blocking loops (fibers/coroutines, the message-loop work from Phase A generalizes here).
- Parallelize the interpreter / compat layers / crypto / networking where the hardware allows.
- Audit every synchronous "trap" (busy-waits, blocking calls, single-threaded chokepoints) and async/parallelize it.
