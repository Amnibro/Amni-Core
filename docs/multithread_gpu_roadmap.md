# Amni-Core: multi-threading + integrated-GPU graphics roadmap (2026-06-17)

the maintainer's direction: real multi-threading and using a GPU for the graphics display. These two converge —
a thread scheduler makes GUI apps concurrent (the interactive-GUI unlock), and a GPU display path offloads
the per-frame compositing the CPU does today.

## A. Multi-threading
Primitives (proven): `amni_sub_coro_switch(save_rsp, load_rsp, cr3)` (full register/stack switch),
`amni_sub_seed_stack(stack, size, fn)` (bootstrap a stack to enter fn), `amni_setjmp/longjmp`.

- **Phase A1 — cooperative kernel threads — DONE (v3.337).** amni_kth_create/yield/exit/run, shared CR3,
  round-robin. Verified: 3 threads interleave ABCABCABCABC. True mid-function yield/resume on per-thread stacks.
- **Phase A2 — integrate the scheduler with the desktop frame loop.** Run the desktop as one thread; let
  other threads (apps, background work) yield cooperatively. The frame loop calls amni_kth_yield() each frame.
- **Phase A3 — INTERACTIVE GUI (the payoff).** Each Win32/native GUI app runs as a thread. win_GetMessageA,
  when its queue is empty, calls amni_kth_yield() instead of returning WM_QUIT -> the app's message loop
  parks; the desktop runs, routes clicks/keys into the app's queue (msg_post), then yields back -> the app
  wakes, dispatches to its WndProc, repaints. Windows stay live + interactive. (Verify via the QMP
  screenshot+click harness now that it works headless.)
- **Phase A4 — preemptive threads (optional, substrate mode).** Under the kernel substrate (own IDT, S0-S5
  done), a timer interrupt preempts + context-switches for true parallelism/fairness. Boot-Services mode
  stays cooperative (firmware owns the timer).
- **Phase A5 — SMP (later).** Bring up APs (per the substrate) for real multi-core.

## B. Integrated GPU for graphics display
Today: the desktop composites in software into the CPU backbuffer, then gop->blt (dirty-rect, v3.314) to
the framebuffer. Goal: drive a GPU for the scanout + compositing.

- **Phase B1 — virtio-gpu in QEMU (the testable first step).** Switch the VM to `-device virtio-gpu` and
  write a minimal virtio-gpu driver: virtio PCI transport (find the device, set up virtqueues), then the GPU
  command protocol -- RESOURCE_CREATE_2D, RESOURCE_ATTACH_BACKING (our backbuffer), SET_SCANOUT,
  TRANSFER_TO_HOST_2D + RESOURCE_FLUSH (present). This gives a real GPU command model verifiable in QEMU,
  and the present path replaces gop->blt with a GPU transfer+flush. The dirty-rect logic maps directly onto
  TRANSFER_TO_HOST_2D rectangles.
- **Phase B2 — move compositing to the GPU.** Blits/scales/glass-blur as GPU operations (virtio-gpu 3D /
  virgl, or compute) instead of CPU loops -- this is where the perf bottleneck (glass blur, v3.317 timing)
  goes away.
- **Phase B3 — real hardware (the maintainer's iGPU / 7800 XT) via LinuxKPI.** Per docs/gpu_rendering_scoping.md:
  reuse the Linux amdgpu driver through a LinuxKPI-style kernel-API shim + Mesa userspace over the DRM ioctl
  ABI, rather than writing an AMD driver from scratch. virtio-gpu (B1/B2) proves the GPU command model and
  display pipeline first; the real-silicon path swaps the backend. Real-silicon-gated (can't verify headless).

## Sequencing
A2/A3 first (cooperative scheduler is done and unlocks interactive GUI, all verifiable via the QMP
screenshot harness). Then B1 (virtio-gpu) for a real GPU display path in QEMU. B3 (real AMD via LinuxKPI) is
the hardware-session endgame. Preemptive (A4) + SMP (A5) ride on the substrate mode.
