# Guardian Council v1.0.8 — Fine-Tuning Libraries

## Architect
Ship `peft_gw` / `lora_gw` / `qlora_gw` / `axolotl_gw` / `trl_gw` / `unsloth_gw` / `llama_factory_gw`. Consistent `_gw` suffix across all 7 keeps the tier uniform and dodges any future base collision with underlying PEFT/LoRA core tensors.

## Sentinel
Per-module gates:
- peft_gw (amni_peft_): adapter method allowlist bitmap — rejected_adapter_method.
- lora_gw (amni_lorg_): rank cap — rejected_lora_rank.
- qlora_gw (amni_qlrg_): quantization bit-width allowlist (4/8 typical) bitmap — rejected_quant_bits.
- axolotl_gw (amni_axlg_): config preset length pin — rejected_preset_len.
- trl_gw (amni_trlg_): RLHF algorithm allowlist bitmap — rejected_rlhf_algo.
- unsloth_gw (amni_unsg_): context length range — rejected_ctx_len.
- llama_factory_gw (amni_llfg_): training stage allowlist bitmap — rejected_train_stage.

## Scholar
0 base collisions, 0 prefix collisions. `lora_gw` is distinct from `lorawan.h` (different base names). `llama_factory_gw` is distinct from existing `llama_cpp.h` / `llamaguard_gw.h` / `llamaindex.h`.

## Engineer
Identical skeleton to v1.0.7: fixed-size init, single gate fn, typed rejected counter per module, zero heap, no comments, no empty lines.

## Pathfinder
Next: **v1.0.9 Quantization Toolkits** — bitsandbytes_gw, gptq_gw, awq_gw, exllama_gw, llama_cpp_quant_gw, ggml_gw, optimum_quant_gw.

**Vote: 5/5 ship.**
