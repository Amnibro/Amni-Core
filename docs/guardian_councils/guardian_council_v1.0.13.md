# Guardian Council v1.0.13 — Speech/TTS Stacks

## Architect
Ship `whisper_gw` / `coqui_tts_gw` / `piper_tts_gw` / `bark_gw` / `elevenlabs_gw` / `speechbrain_gw` / `vosk_gw`. Consistent `_gw` suffix.

## Sentinel
Per-module gates:
- whisper_gw (amni_wspg_): model size allowlist bitmap — rejected_model_size.
- coqui_tts_gw (amni_coqg_): voice id allowlist bitmap — rejected_voice_id.
- piper_tts_gw (amni_pprg_): phoneme length cap — rejected_phoneme_len.
- bark_gw (amni_barg_): preset allowlist bitmap — rejected_preset.
- elevenlabs_gw (amni_elvg_): stability range (0..100 integer) — rejected_stability.
- speechbrain_gw (amni_spbg_): task allowlist bitmap — rejected_task.
- vosk_gw (amni_voskg_): grammar length pin — rejected_grammar_len.

## Scholar
0 base collisions (piper_tts_gw distinct from piper.h). 0 prefix collisions.

## Engineer
Identical skeleton. Zero heap, no comments, no empty lines, ternaries.

## Pathfinder
Next: **v1.0.14 Video Processing Libraries** — ffmpeg_gw, opencv_video_gw, moviepy_gw, decord_gw, av_gw, vidgear_gw, pyav_gw.

**Vote: 5/5 ship.**
