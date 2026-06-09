# Guardian Council v1.0.14 — Video Processing Libraries

## Architect
Ship `ffmpeg_gw` / `opencv_video_gw` / `moviepy_gw` / `decord_gw` / `av_gw` / `vidgear_gw` / `pyav_gw`. Consistent `_gw` suffix.

## Sentinel
Per-module gates:
- ffmpeg_gw (amni_ffmg_): encoder allowlist bitmap — rejected_encoder.
- opencv_video_gw (amni_ocvvg_): fps range (1..240) — rejected_fps.
- moviepy_gw (amni_mvpg_): duration cap (seconds) — rejected_duration.
- decord_gw (amni_dcrg_): frame index cap — rejected_frame_index.
- av_gw (amni_avg_): container format allowlist bitmap — rejected_container.
- vidgear_gw (amni_vdgg_): stream source allowlist bitmap — rejected_stream_source.
- pyav_gw (amni_pavg_): codec context allowlist bitmap — rejected_codec_ctx.

## Scholar
0 base collisions, 0 prefix collisions — clean audit.

## Engineer
Identical skeleton. Zero heap, no comments, no empty lines, ternaries.

## Pathfinder
Next: **v1.0.15 Data Validation Libraries** — pydantic_gw, marshmallow_gw, cerberus_gw, voluptuous_gw, schema_gw, jsonschema_gw, attrs_gw.

**Vote: 5/5 ship.**
