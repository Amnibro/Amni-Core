# Guardian Council — v0.19.0 "Session"

**Date:** 2026-04-19
**Theme:** What a real user touches every minute. Login, the running session, screen lock, the status tray, battery, per-app audio, input method.

## Verdict: 5-0 BUILD

### Architect
Every module is a session-layer service that turns a logged-in user into an interactive desktop. login_mgr drives boot → greeter → session_start. user_session owns the per-user runtime (XDG_RUNTIME_DIR, env, D-Bus user bus). screen_lock is a guard around the active session. systray is the visible status surface. battery and audio_session are the two daily-touched indicators. ime is the input pathway for non-Latin text. They compose: login_mgr starts user_session; user_session hosts systray/battery/audio_session/ime; screen_lock suspends interactivity.

### Sentinel
- **login_mgr**: greeter cannot start a session without successful auth; max bad-auth before lockout.
- **user_session**: only one active session per uid; session_close releases resources (cannot leak `XDG_RUNTIME_DIR`).
- **screen_lock**: cannot unlock without the same uid that locked it; brute-force backoff after N failures.
- **systray**: at most N icons, dedupe by app+id; remove returns the slot.
- **battery**: percent ∈ [0, 100]; `low_threshold` triggers the low hook exactly once until charging resumes.
- **audio_session**: volume ∈ [0, 100]; mute is a separate flag (preserves volume); only one default sink.
- **ime**: commit clears composition; cancel discards composition; candidate index in range.

### Scholar
- Display manager: gdm/lightdm/sddm. Greeter authenticates via PAM, then forks the user session.
- D-Bus session bus: per-uid bus on `$XDG_RUNTIME_DIR/bus`.
- freedesktop.org StatusNotifierItem (modern systray spec).
- ACPI battery: `_BST` (state) + `_BIF` (info). Linux exposes via `/sys/class/power_supply/BAT0/`.
- PulseAudio/PipeWire: per-stream volume + default sink/source; `pactl set-sink-volume`.
- IBus/Fcitx: composition string + candidate window + commit on Enter.

### Engineer
Files:
- `login_mgr.c` / `login_mgr.h`
- `user_session.c` / `user_session.h`
- `screen_lock.c` / `screen_lock.h`
- `systray.c` / `systray.h`
- `battery.c` / `battery.h`
- `audio_session.c` / `audio_session.h`
- `ime.c` / `ime.h`

Caps: 4 sessions max, 8 systray icons, 8 audio streams, 16 IME candidates × 64-char composition.

### Pathfinder
Independent modules. Target: +70 asserts, 0 failures.

## Decision
5-0 **BUILD**.
