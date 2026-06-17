# GPU-native rendering — scoping & honest constraints (2026-06-17)

Goal: move Amni-Core's desktop rendering onto the GPU for performance (the maintainer's #1 perf ask).

## Current path (what runs today)
- Desktop is composited in **software** into a CPU backbuffer `c->bb` (all `gfx_*` ops in gfx.c: wallpaper blit, glass blur, shadows, window/app draw).
- Each frame, `gfx_flip()` (gfx.c:289) does `gop->blt(... EfiBltBufferToVideo ...)` — a **full-frame copy** of `c->bb` (stride*h*4 bytes; ~11 MB at 1920x1440) to the GOP framebuffer. Fallback is a manual `for` copy.
- So per-frame CPU cost = software compositing + an 11 MB blit. This is the bottleneck (shadows were the worst offender — already cached in v3.309).

## Existing GPU scaffolding (status)
Files present: `pm4.c`, `sdma.c`, `ring_buffer.c`, `kernel_amdgpu.c`, `gpu_draw.c`, `gpu_mem.c`, `gpu_governor.c`, `gpu_auto.c`, `compositor.c`, `display_mgr.c`, `render3d.c`, `pipeline_phase1.c`, `compute.c`.
- `amni_gpu_auto_register_all()` IS called at boot (efi_main.c:6820) — registers GPUs.
- BUT `kernel_amdgpu.c` is **CPU-simulated** ("For sim: simple sequential add — real HW uses `__builtin_amdgcn_ds_swizzle`"). The PM4/SDMA rings are a proof-of-concept of the command model, not driving a real GPU's scanout.
- `compositor.c` is a **software** compositor (CPU pixel helpers `cp_r/cp_g/cp_b`), not GPU shaders.
- Net: rich command-model scaffolding exists; nothing yet drives a real GPU display pipeline.

## THE constraint (why the autonomous loop can't do this)
**QEMU (`-vga std`) has no AMD GPU.** True GPU-native rendering — real ring submission, SDMA, display-controller scanout — can only be developed and verified on **real silicon** (the maintainer's Radeon 7800 XT; per memory `HIP_VISIBLE_DEVICES=1`). The headless QEMU loop cannot exercise or verify a GPU path. So:
- **CPU perf wins stay the loop's lane** (verifiable headless): shadow caching (done), wallpaper caching (done), blur radius, dirty-rect / partial-flip (only blit changed regions instead of the full 11 MB every frame — big, verifiable win), caching static chrome.
- **GPU-native is a hardware-gated arc** to develop WITH the maintainer on his machine, not autonomously.

## Concrete next rungs
CPU (loop can verify headless):
1. **Dirty-rect flip** — track changed regions; `gop->blt` only those rects instead of the whole frame. Cuts the 11 MB/frame blit to near-zero when little moves (idle desktop). Highest-leverage CPU perf win left.
2. Cache the composited static chrome (taskbar/dock) like the wallpaper.

GPU (real-HW, with the maintainer):
3. Init the real AMD GPU + display controller; allocate a GPU-visible scanout; present the existing `c->bb` via **SDMA copy** to GPU scanout (replaces `gop->blt`). Smallest real-GPU win.
4. Move the compositor (blur/blend/scale) to GPU shaders; render windows as GPU textures (ties into the GPU-first display unification north star).

## Recommendation
Loop keeps shipping CPU perf (start with dirty-rect flip). Schedule a dedicated GPU bring-up session on real hardware with the maintainer for rungs 3-4 — it's the only way to verify them.
