# What It Takes to Launch Real Programs As-Is on Amni-Core

Analysis date: 2026-06-22. Scope: running **real, unmodified binaries** — (A) Windows apps via Wine, (B) Windows apps natively (PE loader + win32 shims), (C) Linux apps. "As-is" = the actual shipped binary, no recompile, no Amni-specific build.

## TL;DR — the one thing that unlocks the most

All three paths converge on a single keystone: **the Linux layer's cooperative scheduler.** It has no preemption, its "blocking" is bounded spin/park loops (not real wait queues), and signals are mostly no-ops. This is:

- the exact wine blocker (`wineboot` can't reliably accept its 2nd client connection — v3.515),
- the wall for arbitrary multi-threaded Linux programs,
- and since the Windows *giants* (Steam/Chrome/Electron) route through Wine, it gates them too.

**Build a real preemptive scheduler + wait queues + minimal signal delivery for the Linux layer, and it cascades into all three paths.** Everything else is breadth-grinding that the codebase is already instrumented to do cheaply.

---

## Path A — Windows apps via Wine  *(the chosen road for the giants)*

**State (verified this session):** wine-9.17's `wine64`/`wineserver` run as real ELF binaries (musl ld.so links them, ntdll.so initializes, 0 ENOSYS). The wineserver IPC **handshake works** — AF_UNIX connect/accept, SCM_RIGHTS fd-passing both ways, `init_first_thread`, `new_process`/`new_thread`, KUSER_SHARED_DATA mapped. **`wineboot --init` runs**: registry key creation, 48 server requests served, all syscalls it uses implemented.

**Blocker (current):** `wineboot` spawns a second client connection (for a worker thread); wineserver doesn't reliably `accept()` it under the cooperative scheduler. It's timing-sensitive (a Heisenbug — adding trace code changes whether it works). `wineboot` exits code 1 on the resulting `recvmsg` EAGAIN. This is a scheduler problem, **not** a missing syscall.

**What it takes to a real Windows GUI app:**
1. **Preemptive scheduler + real wait queues** for the Linux layer — fixes the multi-connection accept (THE blocker). *(shared keystone)*
2. Finish `wineboot --init` to completion (services.exe spawn via the double-fork; likely falls out of #1 + lifting the COW-fork child cap).
3. A **display target for Wine** — point wine's gdi/winex11 at Amni-Core's kernel-resident X server (X apps already run, see Path C) or wine's own driver onto the framebuffer.
4. **Mesa software GL** for rendering (already proven for Linux OpenGL apps) so wined3d/D3D→GL works without a GPU.
5. Stage the actual app + its DLL/.so dependency closure.

**Verdict:** This is the right road for the giants (the project already pivoted here away from native shimming). Gated almost entirely on the scheduler keystone; after that it's wiring (display + GL) + dependency staging, not research.

---

## Path B — Windows apps natively  *(PE loader + win32 shims, no Wine)*

**State:** The **loader is real and done** — `loader_pe.c` parses PE32/PE32+, maps sections, applies base relocations, resolves regular + delay imports + exports; `exec.c` sets up TEB/PEB/TLS, runs TLS callbacks, enters with the correct x64 ABI. A **real unmodified app reached its on-screen window: 7-Zip File Manager** (the furthest real-app result). An in-house PE renders cleanly in the substrate desktop with 0 faults.

**Gap:** breadth/fidelity of the Win32/NT environment behind the loader (~220 shimmed functions; ~45 real, ~50 facades, ~125 stubs):
- **GDI/USER32** is thin (TextOut + solid rects). Real apps need DIBSections, BitBlt/StretchBlt, fonts/GetTextMetrics, GetDeviceCaps, common controls, real dialogs.
- **No registry** (ntdll/advapi32 reg calls return NOT_FOUND) — most apps read HKLM/HKCU on startup.
- **No real COM** (CoCreateInstance always fails).
- **No real threading** (`CreateThread`/`_beginthreadex` fail; critical sections are no-ops).
- "Facade" stubs that return success without filling out-params → latent crashes on uninitialized derefs.

**What it takes:**
- A **modest GDI-only app** (or a real app's launcher/error dialog): incremental thunk grinding — GDI breadth + an in-RAM registry hive + real threading wired to the substrate scheduler. **Days-to-weeks of grind, not a research problem** (the path is proven by 7-Zip).
- The **giants (Steam, Chromium/Electron, Servo)**: **not reachable natively.** Each needs hundreds of cooperating DLLs, multiprocess/threading, a display server, and a full D3D/GL stack. Hand-reimplementing that surface is the dead-end the project already abandoned (changelog v3.420) → **use Wine (Path A).**

**Verdict:** Native is the right tool only for small/simple Windows apps. For anything big, native is the wrong door — Wine is the answer.

---

## Path C — Linux apps

**State (genuinely strong):** Real unmodified binaries run end-to-end, verified with real output:
- **Node.js v22** (stock) — runs JS, real TLS/HTTPS to api.anthropic.com with cert validation, WebAssembly, child_process.
- **busybox** (Alpine) — shell, coreutils.
- **Real X11 GUI apps** — xeyes (tracks the live mouse), xcalc, oclock — via a real X protocol + input pipeline.
- **Real SDL2 games** — sopwith, toppler (playable, with audio).
- **Real Mesa OpenGL** (software llvmpipe/OSMesa).
- Dynamic linking is done by the **real ld-musl/ld.so in userspace** (the kernel only loads the interpreter + handles static-PIE RELATIVE relocs); ~134 syscall numbers implemented; real `SYSCALL`/`SYSRET` via LSTAR.

**Gap for *arbitrary* programs:**
1. **No preemption** + spin-cap pseudo-wait-queues — the #1 limiter; any userspace busy-wait or tight producer/consumer between threads can stall (this is the wine deadlock). *(shared keystone)*
2. **Signals mostly no-ops** — SIGCHLD/SIGPIPE/SIGALRM/custom handlers don't deliver.
3. **ENOSYS tail** — anything outside ~134 syscalls returns -38 (inotify, splice/sendfile, prctl subfns, clone3, pidfd, etc.). Cheaply discoverable: the kernel logs the exact missing set per binary (`g_lx_enosys[]`).
4. **Shallow process model / caps** — 16 thread slots, 8 COW-fork children, simplified wait4/zombies, stubbed pgid/sid/job-control; faked statfs; symlinks no-op.

**What it takes:** preemptive scheduler + real wait queues (keystone), real signal delivery (≥ SIGCHLD/SIGPIPE/SIGALRM), fill the ENOSYS tail on-demand per target, lift the thread/fork caps + real zombie reaping for deeper process trees.

**Verdict:** CLI tools and single/lightly-threaded GUI apps **already work as-is.** The wall for heavy multi-process/multi-threaded servers (and Wine) is the scheduler + signals, not the loader or syscall breadth.

---

## Recommended sequencing (highest leverage first)

1. **Preemptive scheduler + real wait queues + minimal signals for the Linux layer.** Single biggest unlock — cascades into A (wine multi-connection), C (concurrent Linux programs), and therefore the giants. The kernel already has a preempt ISR for kernel threads and a `g_preempt_safe` critical-section flag; the work is driving Linux contexts with it safely across syscall/COW-switch sections, plus replacing spin-cap loops with real wait/wake.
2. **Finish wineboot --init → a first real Windows app under Wine** (display wiring to the X server + Mesa swrast + dependency staging). This is the path to Steam/Claude-Desktop/Amni-Browse.
3. **Real signal delivery** (parallel to #1; needed by node servers, wineserver, most real software).
4. **Native PE path:** keep for *small* Windows apps only — add GDI breadth + an in-RAM registry + thread wiring opportunistically; do **not** chase giants here.
5. **Fill ENOSYS tails + lift process caps** on-demand as specific targets are run (cheap, well-instrumented).

## Key files
- Wine/Linux ABI: `src/kernel/linuxabi.c` (syscall dispatch + cooperative scheduler `lx_run_one`/`lx_park` + clone/COW fork), `src/kernel/efi_syscalls.c` (fd table, pipes, AF_UNIX, epoll, `amni_fork_cow_cr3`), `src/kernel/loader_elf.c`, `src/kernel/linux32.c` (i386), `src/kernel/efi_main.c:3722` (loader→ld.so wiring).
- Native Windows: `src/kernel/loader_pe.c`, `src/kernel/exec.c`, `src/kernel/efi_main.c:2997` (`efi_win_resolve`) + `:2878` (`gui_resolve`), `src/kernel/win32_thunks.c`, `src/kernel/giants/*.c`.
- Preemption seed (kernel threads, not yet driving Linux): `src/kernel/efi_main.c` `amni_sub_start_preempt`/`preempt_isr`; `g_preempt_safe` bracketing.
