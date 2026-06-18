# Giants critical-path verdict (multi-agent assault, 2026-06-18)

Evidence-based assessment of running REAL apps (Steam / Chromium-Electron / Servo/Amni-Browse) on Amni-Core. No toys.

## Verdict

I have the full picture now, and it's substantially more advanced than the recon inputs assume. The recon was written against the old Boot-Services world; the changelog shows the project crossed two giant-gates (substrate mode + EGL/swrast) in the last few days. I'll give you the brutal truth that accounts for BOTH: the GL wall is genuinely climbed on the Linux side, but the Windows giants (Steam, Chromium-Electron, Servo) are gated on a Wine-scale environment that does not exist. Here's the verdict.

---

# BRUTALLY HONEST CRITICAL-PATH VERDICT — real screenshots of Steam / Chromium-Electron / Servo on Amni-Core

## What changed since the recon was written (must say this up front)
The GIANT RECON inputs ("zero GPU/graphics API support," "no WGL/EGL anywhere," "Virtio-GPU dormant 2D-only") are **stale**. The changelog and staged code prove three things the recon assumed impossible are now real:

- **The GL wall is climbed on the Linux personality.** v3.248–v3.250: real **Mesa EGL -> swrast llvmpipe** software-GL context works; `eglinfo` reports swrast; `es2tri` (EGL-on-X11) renders. `osmtri.c` + `qosm.ps1` are a live OSMesa software-triangle harness that hits `OSM-TRI-OK`. Amni-Core did the smart thing: it does NOT write a GL stack, it runs **real vendored Mesa** (`libOSMesa.so.8`, `libEGL_mesa.so.0`, `swrast_dri.so`) staged in `programs/rootfs` and `build/efi_boot`.
- **Substrate mode is proven (v3.373).** Post-ExitBootServices the OS owns GDT/IDT/paging, renders directly to the framebuffer, and runs a **preemptive timer-sliced scheduler** (3 forever-spinning threads, screenshot, 0 faults). This breaks the old "firmware owns scanout" and "non-yielding apps spin forever" walls simultaneously.
- **A real Windows PE app renders its own window in the substrate desktop (v3.380).** `winmsg_gui`: WinMain -> RegisterClass -> CreateWindow -> WM_PAINT TextOut, full message loop, 0 faults, no firmware.

So this is NOT "GL is impossible, give up." It's "the primitives exist; the giants need a Wine-scale environment stacked on top of them." That distinction is the whole verdict.

---

## 1) Per-giant: ordered remaining work, GL-reachability, near-term yes/no

### Amni-Browse (Servo, 117MB PE, WebRender)
WebRender needs a GL/GLES context. On Windows it wants WGL/ANGLE; **the win32 resolver has ZERO `wgl*`/`opengl32`/`egl*` symbols** (confirmed: grep of `win32_thunks.c` for GL = no matches). Servo-as-PE is the wrong door. The right door is the **Linux personality + Mesa swrast** that already renders es2tri.
Ordered work to a real visible Servo window:
1. Build/obtain a **Linux (ELF) Servo**, not the Windows PE — so it links the staged Mesa `libEGL_mesa`/`libGLESv2` instead of WGL.
2. Complete the **Linux .so closure** under Servo (it pulls in far more than Mesa: fontconfig, freetype, harfbuzz, GStreamer, glib, dozens of libs) — currently only a thin rootfs is staged.
3. **Real multithreading + multiprocess** — Servo is aggressively multi-process/multi-threaded; substrate scheduler exists but `fork`/`clone`/full futex/preemptible SSE threads are still partial (v3.376 just added FPU save/restore).
4. A real **X11 or Wayland server + DRM/gbm device nodes** so Servo can present (es2tri used a minimal xcb path; a full browser needs a real display server).
5. Wire Servo's swap/present to the substrate GPU present path (virtio-gpu present infra exists, v3.368–v3.369).
- Reachable WITHOUT a GL stack? **No** — but the GL stack it needs (Mesa swrast) is the one already proven. The blocker is the *environment*, not GL.
- Real running-screenshot near term? **No.** Not days. This is a Linux-userland-completion effort (the honest "Wine/Linux-rootfs-scale" work).

### Steam (5.6MB, DirectX 9 + VGUI2)
This is the **hardest of the three and the recon is correct here.** Steam is a Windows PE that wants `shaderapidx9.dll` / `d3d9.dll` / `dxgi.dll` (hard fail on import resolve) **plus** ~25 Valve engine/launcher/UI DLLs (`steamui`, `engine`, `tier0`, `vstdlib`, `vgui2`, `steamclient64`, security proxies) that **do not exist and cannot be stubbed convincingly** — and there is no D3D9->software or D3D9->Mesa bridge.
Ordered work:
1. A **D3D9/DXGI -> Mesa** translation layer (a real DXVK-on-software, or wined3d-style GL mapping) — the in-tree `dxvk.c` is a no-op draw-call counter, not this.
2. Provide/stub the entire Valve DLL set without crashing on first real use (months).
3. GPU 3D command submission + texture/VRAM management on virtio-gpu (present infra is 2D today).
4. Steam's launcher -> content -> UI chain, each needing the above.
- Reachable WITHOUT a GL stack? **No**, and worse — it needs a **D3D9 stack on top of GL** plus a Valve runtime.
- Real running-screenshot near term? **No. Flatly no.** This is the furthest giant. Don't promise a Steam screenshot.

### Chromium / Claude-Electron (4.1MB proxy)
Chromium = Skia on D3D11/GL, with a software (SwiftShader/llvmpipe) fallback. As a **Windows PE** it walls on `d3d11.dll`/`dxgi.dll`/`opengl32.dll` (none thunked). As a **Linux ELF** it can target the staged Mesa swrast — same door as Servo.
Ordered work: essentially **Servo's list** (Linux build, full .so closure, multiprocess+sandbox, display server) **plus** Chromium's notoriously heavy process model and sandbox (`clone`/namespaces/seccomp paths Chromium insists on). Electron adds Node + the full app bundle on top.
- Reachable WITHOUT a GL stack? **No** — needs Mesa swrast (proven) + a much bigger environment than Servo.
- Real running-screenshot near term? **No.** Heaviest Linux-userland surface of the three browsers; behind Servo.

---

## 2) The single biggest blocker shared by all three
**There is no Wine/Linux-scale execution environment under them.** Concretely: the giants do not fail for lack of a GL renderer anymore (Mesa swrast renders today). They fail because each needs a **full hosted environment** — a real multiprocess/multithread kernel surface, a display server (X11/Wayland) with DRM/gbm device nodes, and the **complete shared-library or DLL closure** their real builds dynamically pull in (Servo/Chromium: hundreds of Linux .so; Steam: a D3D9 stack + ~25 Valve DLLs). Amni-Core has the *primitives* (substrate scheduler, swrast GL, PE+ELF loaders, present pipeline) but not the *integrated environment* that turns primitives into "a 117MB app and its 200 dependencies all load and cooperate." That environment is the wall.

## 3) What the drafted CRT/Win32 import thunks DO and DON'T unblock
The drafted giants (`crt_stdio.c`, `crt_string.c`, `crt_runtime.c`, math thunks) are **real and verified** (UCRT-accurate to 1 ULP / few ULP, compile clean, exported resolvers ready to wire). What they buy:
- **DO:** reduce `WIN-MISS`/crash-on-missing-import. They let a PE get *further* into init without faulting on `printf`/`memcpy`/`sin`/`strtod`/etc. They are why `7zFM` and `Amni-Browse.exe` now reach aws-lc/crypto-init instead of dying at load (WIN-MISS counts dropping 642->634, 128->110). This is genuine forward progress on the **CPU-side runtime**.
- **DON'T:** provide **any** rendering. There is **no GL, no D3D, no WGL/EGL, no advanced GDI bitmap path** in these thunks. They get an app to the point where it asks for a graphics context — and that request still fails on the Windows-PE path. A more-complete CRT makes the app *run*; it does **nothing** to make the app *draw*. Do not let the steady WIN-MISS-reduction graph masquerade as progress toward a rendered screenshot — those are two different axes.

## 4) Honest bottom line — smallest REAL on-screen milestone reachable NEXT
The realistic next real pixels are **NOT** any of the three named giants. They are:
- **Already done / extend it:** a **real Windows PE app rendering its own window in the substrate desktop** — `winmsg_gui` does this today (v3.380, WM_PAINT TextOut, 0 faults). The smallest *new* real milestone is **a partial real-world GDI app** (e.g. **7-Zip's `7zFM`** reaching its main window frame, or a real app's **launcher window / error dialog**) — GDI/USER32-only apps that don't ask for a 3D context. 7zFM is already the closest (imports down to 110, clears WM_CREATE).
- **On the Linux side:** extend the **es2tri/osmtri swrast triangle** into a slightly larger real GL app (a real `glxgears`/`es2gears`-class binary) presenting through the substrate — that's a real GL-rendered screenshot, just not a browser.

The three named giants (**Steam, Chromium-Electron, Servo**) are each gated on **a GL stack (have it: Mesa swrast) PLUS a Wine-scale environment (do not have it)**. Ordering by reachability: **Servo (Linux) < Chromium-Electron (Linux, heavier) << Steam (needs D3D9->GL + Valve runtime, furthest)**. None is a near-term screenshot. Anyone showing you a "Steam running" or "Servo rendering a page" screenshot in the next stretch should be assumed faked or a toy until it survives the real .so/DLL closure.

## 5) Prioritized next-steps for the main loop
1. **Lock in a real GDI-app screenshot: drive `7zFM` to its main window** post-substrate. Wire the verified `crt_*` resolvers into `win32_thunks.c`, grind the remaining ~110 imports, get the file-manager frame on screen. This is the closest *real, non-toy, named-app* pixel and it needs no GL. **Do this first.**
2. **Promote the swrast proof to a presented frame:** take the working **Mesa EGL/swrast** (es2tri) and route its output through the **substrate virtio-gpu present** path (v3.368–v3.369 infra) so a real GL app shows on the actual desktop, not just a serial `OSM-TRI-OK`. This is the GL-screenshot beachhead.
3. **Build the Linux .so-closure tooling** (the SHUNT dep-grab from v3.364–v3.365 generalized to ELF/`DT_NEEDED`): auto-resolve and stage the full dependency tree of a Linux binary. This is the single highest-leverage investment toward *any* browser, because the giants' real blocker is the environment closure.
4. **Harden multithreading/multiprocess in substrate:** finish preemptible SSE threads (v3.376 started it), then `clone`/`futex`/process spawn — the prerequisite both browsers hard-require.
5. **Stand up a minimal real display server** (X11 or Wayland) on DRM/gbm nodes so a multi-window app can present; the xcb path es2tri used is too thin for Servo/Chromium.
6. **Only after 3–5: attempt a Linux Servo build** as the first browser target. **Defer Steam** until a D3D9->Mesa translation layer exists — it is months out and should not be on the near-term board.

Net: the project is in much better shape than the recon claims — it genuinely climbed the GL wall and the substrate wall this week — but the honest near-term screenshot is **7-Zip's window or a swrast GL gear**, not Steam, Chromium, or Servo. Those three are real targets, not theater, but they sit behind a Linux-rootfs/Wine-scale environment that still has to be built.

## GL/GPU reality

This is the final, decisive piece. Real vendored Mesa software stack is staged: `libOSMesa.so.8`, `libEGL_mesa.so.0`, `libGLESv2.so.2`, and critically `dri/swrast_dri.so` (the Mesa llvmpipe/softpipe software rasterizer). The strategy is confirmed: don't write a GL stack, run real Mesa's software renderer on the Linux personality. I have everything needed for a thorough, honest assessment.

---

# Amni-Core GPU / OpenGL reality — brutally honest assessment

## TL;DR
Amni-Core has **no OpenGL or Vulkan implementation of its own, and none is intended.** The three "GPU" C files with promising names (`vulkan_icd.c`, `dxvk.c`, `render3d.c`) are not a graphics stack — two are bookkeeping stubs that count draw calls without touching a pixel, and the third is a 110-line standalone software triangle painter wired to nothing. The actual GPU capability today is **2D-only virtio-gpu present** (a glorified framebuffer flip). The real plan for giving Servo/Chromium/Steam a GL context is sound and partially staged: **run unmodified Mesa's software rasterizer (`swrast_dri.so` / llvmpipe) on the Linux personality** — Amni-Core never writes GL, it hosts Mesa. That stack is vendored but not yet runnable, because the Linux-userland prerequisites under it (threads-with-preemption, multiprocess, a real X11/Wayland server, DRM/gbm device nodes, the full .so closure) aren't finished.

---

## (1) Does Amni-Core have ANY GL/Vulkan implementation?

**No.** Concretely:

- **`src/kernel/vulkan_icd.c`** — named like a Vulkan ICD, but it is a command-buffer *accounting* simulator. `amni_vk_queue_submit()` (line 115) "executes" a command buffer by doing `ctx->draw_calls++; ctx->triangles_submitted += param1/3;`. There is no rasterizer, no shader execution, no memory, no image. It writes zero pixels.
- **`src/kernel/dxvk.c`** — named after the real DXVK (D3D→Vulkan), but it just forwards D3D-shaped calls into the same no-op `amni_vk_*` counters. `amni_dxvk_present()` increments `present_count`. Nothing renders.
- **`src/kernel/render3d.c`** — the one *real* renderer: a genuine software triangle rasterizer (edge functions, barycentric coords, depth buffer, Gouraud interpolation) at lines 42–114. But it is a fixed-function toy: no GL/GLES API surface, no shaders, no textures, no clipping, no projection matrices. Critically, it and the two stubs above are referenced **only in `tests/test_kernel.c`** — `efi_main.c` never calls them. They are not in the desktop or boot render path at all.
- **`kernel_amdgpu.c`** — AMDGCN compute kernel *source* (`gfx1030`), but self-documented "For sim" with no real dispatch path; the PM4/SDMA/ring scaffolding (`pm4.c`, `sdma.c`, `ring_buffer.c`) is a proof-of-concept of the command model, CPU-simulated, driving no real scanout.
- **No GL symbols anywhere in the kernel.** Grep for `glClear/glDrawArrays/eglMakeCurrent/vkCreateInstance/libGL` finds matches **only** in the `programs/` test clients and vendored `.so` files — i.e., things that *consume* a
