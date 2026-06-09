# Guardian Council v1.0.11 — Image Processing Libraries

## Architect
Ship `pillow_gw` / `opencv_gw` / `scikit_image_gw` / `imageio_gw` / `wand_gw` / `pyvips_gw` / `mahotas_gw`. Consistent `_gw` suffix; 0 collisions.

## Sentinel
Per-module gates:
- pillow_gw (amni_pilg_): format allowlist bitmap — rejected_format.
- opencv_gw (amni_ocvg_): channel count cap (1..4) — rejected_channels.
- scikit_image_gw (amni_skig_): filter kernel size cap — rejected_kernel_size.
- imageio_gw (amni_imig_): codec allowlist bitmap — rejected_codec.
- wand_gw (amni_wndg_): magick operation allowlist bitmap — rejected_operation.
- pyvips_gw (amni_pvpg_): tile size range — rejected_tile_size.
- mahotas_gw (amni_mhtg_): feature descriptor allowlist bitmap — rejected_descriptor.

## Scholar
0 base collisions (wand_gw distinct from wandb.h/wandb_gw.h). 0 prefix collisions.

## Engineer
Identical skeleton. Zero heap, no comments, no empty lines, ternaries.

## Pathfinder
Next: **v1.0.12 Audio Processing Libraries** — librosa_gw, soundfile_gw, pydub_gw, torchaudio_gw, essentia_gw, madmom_gw, pyaudio_gw.

**Vote: 5/5 ship.**
