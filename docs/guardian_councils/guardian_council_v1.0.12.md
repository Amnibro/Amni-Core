# Guardian Council v1.0.12 — Audio Processing Libraries

## Architect
Ship `librosa_gw` / `soundfile_gw` / `pydub_gw` / `torchaudio_gw` / `essentia_gw` / `madmom_gw` / `pyaudio_gw`. Consistent `_gw` suffix.

## Sentinel
Per-module gates:
- librosa_gw (amni_lrsg_): sample rate allowlist bitmap — rejected_sample_rate.
- soundfile_gw (amni_sfg_): subtype allowlist bitmap — rejected_subtype.
- pydub_gw (amni_pdbg_): segment length cap (ms) — rejected_segment_len.
- torchaudio_gw (amni_tadg_): n_fft length pin — rejected_nfft.
- essentia_gw (amni_essg_): feature extractor allowlist bitmap — rejected_extractor.
- madmom_gw (amni_mdmg_): frame size range — rejected_frame_size.
- pyaudio_gw (amni_pydg_): channel count cap — rejected_channel_count.

## Scholar
0 base collisions, 0 prefix collisions — clean audit.

## Engineer
Identical skeleton. Zero heap, no comments, no empty lines, ternaries.

## Pathfinder
Next: **v1.0.13 Speech/TTS Stacks** — whisper_gw, coqui_tts_gw, piper_tts_gw, bark_gw, elevenlabs_gw, speechbrain_gw, vosk_gw.

**Vote: 5/5 ship.**
