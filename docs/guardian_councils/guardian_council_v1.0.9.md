# Guardian Council v1.0.9 — Quantization Toolkits

## Architect
Ship `bitsandbytes_gw` / `gptq_gw` / `awq_gw` / `exllama_gw` / `llama_cpp_quant_gw` / `ggml_gw` / `optimum_quant_gw`. All 7 `_gw` to keep the quant tier uniform and disambiguate from any kernel-level quantization primitives.

## Sentinel
Per-module gates:
- bitsandbytes_gw (amni_bnbg_): quant-mode allowlist bitmap — rejected_quant_mode.
- gptq_gw (amni_gptq_): group-size cap — rejected_group_size.
- awq_gw (amni_awqg_): bit-width allowlist bitmap (4/8) — rejected_bit_width.
- exllama_gw (amni_exlg_): batch size range — rejected_batch_size.
- llama_cpp_quant_gw (amni_lcqg_): quant type allowlist bitmap (Q4/Q5/Q6/Q8) — rejected_quant_type.
- ggml_gw (amni_ggmg_): tensor dimension cap — rejected_tensor_dim.
- optimum_quant_gw (amni_optq_): backend allowlist bitmap — rejected_quant_backend.

## Scholar
0 base collisions (exllama_gw is distinct from exllama.h; llama_cpp_quant_gw is distinct from llama_cpp.h). 0 prefix collisions.

## Engineer
Identical skeleton. Zero heap, no comments, no empty lines, ternaries.

## Pathfinder
Next: **v1.0.10 Diffusion Toolkits** — diffusers_gw, stable_diffusion_gw, comfyui_gw, invokeai_gw, automatic1111_gw, flux_gw, sdxl_gw.

**Vote: 5/5 ship.**
