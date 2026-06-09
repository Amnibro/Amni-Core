# Guardian Council — v0.28.0 "Surface"

Convened 2026-04-19 for autonomous /loop tick. 7 candidate modules surfaced after pre-check (0 collisions against the 200 existing headers).

## Candidates
pipewire_pulse, bluez_obex, xrandr, wayland_seat, at_queue, anacron, gsettings

## Architect
v0.27.0 wrapped armor around binary/firmware/hardware. v0.28.0 turns to the *surface* the user touches: sound-server compat shim, bluetooth file transfer, display layout, input focus, admin job queues, catchup scheduling, settings store. All seven are pre-existing clean namespaces. 0 collisions confirmed. **BUILD.**

## Sentinel
Each module must have a typed rejection path:
- **pipewire_pulse**: duplicate sink/source name; bad format enum.
- **bluez_obex**: transfer to unknown remote; empty path.
- **xrandr**: bad rotation enum; mode ∉ registered mode list.
- **wayland_seat**: focus on non-registered client id.
- **at_queue**: execute time in past; unknown job id.
- **anacron**: period_days==0; empty job name.
- **gsettings**: key path must begin with '/'; type mismatch on set.
Counter fields for each. **BUILD.**

## Scholar
- **pipewire_pulse**: PulseAudio semantics — sinks and sources as separate lists; default sink index.
- **bluez_obex**: OBEX Object Push Profile — transfer state {IDLE, SENDING, DONE, FAILED}.
- **xrandr**: RandR — per-output mode + rotation {NORMAL, LEFT, RIGHT, INVERTED} + position.
- **wayland_seat**: seat capabilities bitmask {POINTER, KEYBOARD, TOUCH}, focus = single client id or 0 for none.
- **at_queue**: absolute epoch seconds; first-fit scan for due jobs with `tick(now_secs)`.
- **anacron**: period_days, timestamp, catch-up on `run(now_day)`.
- **gsettings**: schema/key addressed by '/'-path; typed values {bool, int, string}.

All historically accurate. **BUILD.**

## Engineer
Array caps: pipewire_pulse 8 sinks + 8 sources; bluez_obex 8 transfers; xrandr 4 outputs × 8 modes per output; wayland_seat 16 clients, single seat singleton; at_queue 16 jobs; anacron 8 jobs; gsettings 32 keys. All fixed-size, zero heap. **BUILD.**

## Pathfinder
Build order: pipewire_pulse, bluez_obex, xrandr, wayland_seat, at_queue, anacron, gsettings. ~110 new T() calls projected. Target: 2477 + ~110 = ~2587 passes, 0 fails. **BUILD.**

## Verdict: 5-0 BUILD.
