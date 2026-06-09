# Guardian Council v1.0.10 — Diffusion Toolkits

## Architect
Ship `diffusers_gw` / `stable_diffusion_gw` / `comfyui_gw` / `invokeai_gw` / `automatic1111_gw` / `flux_gw` / `sdxl_gw`. Consistent `_gw` suffix; one base pivot (comfyui → comfyui_gw).

## Sentinel
Per-module gates:
- diffusers_gw (amni_dfsg_): scheduler allowlist bitmap — rejected_scheduler.
- stable_diffusion_gw (amni_sdfg_): inference step count cap — rejected_steps.
- comfyui_gw (amni_cfyg_): node graph depth cap — rejected_graph_depth.
- invokeai_gw (amni_ivag_): image dimension range (256..2048 typical) — rejected_image_dim.
- automatic1111_gw (amni_a1g_): extension allowlist bitmap — rejected_extension.
- flux_gw (amni_fluxg_): guidance scale range (as integer scaled) — rejected_guidance.
- sdxl_gw (amni_sdxlg_): refiner stage allowlist bitmap — rejected_refiner_stage.

## Scholar
1 base collision: comfyui.h exists → resolved via `comfyui_gw` suffix. 0 prefix collisions. flux_cd.h is distinct base from flux_gw.

## Engineer
Identical skeleton. Zero heap, no comments, no empty lines, ternaries.

## Pathfinder
Next: **v1.0.11 Image Processing Libraries** — pillow_gw, opencv_gw, scikit_image_gw, imageio_gw, wand_gw, pyvips_gw, mahotas_gw.

**Vote: 5/5 ship.**
