---
task: v0.32.0 — Trust
date: 2026-04-19
verdict: 5-0 BUILD
---

# Guardian Council — v0.32.0 "Trust"

## Proposal
Seven secrets/containment/desktop-plumbing daemons: **gnome_keyring**, **pulseaudio_server**, **apparmor**, **fail2ban**, **tracker**, **udisks2**, **xorg**.

## Architect
- Clean additions distinct from prior layers:
  - `gnome_keyring` vs. existing `keyring.h` — daemon-level session/item store, not raw keyring API.
  - `pulseaudio_server` vs. `pipewire_pulse` bridge — actual server-mode sink/source with stream clients.
  - `apparmor` vs. `sandbox.h` — MAC profile table (enforce/complain/disable modes + path prefix), not seccomp-shape.
  - `fail2ban` — log-watch ban table, distinct from `ufw.h` rule table.
  - `tracker` — filesystem content indexer with per-extension queues.
  - `udisks2` vs. `automount.h` — block device metadata/mount coordinator, not systemd auto-mount unit.
  - `xorg` vs. `wayland_seat.h` / `xrandr.h` — X11 server core (clients × windows), not rotate/focus.
- **Verdict:** BUILD.

## Sentinel
- Typed rejection per module:
  - gnome_keyring → `rejected_bad_type`, `rejected_dup_label`, `rejected_locked`, `rejected_unknown`.
  - pulseaudio_server → `rejected_bad_format`, `rejected_no_sink`, `rejected_full`.
  - apparmor → `rejected_bad_mode`, `rejected_dup_profile`, `rejected_no_match`.
  - fail2ban → `rejected_dup_jail`, `rejected_zero_retries`, `rejected_bad_ip`.
  - tracker → `rejected_dup_path`, `rejected_empty_path`, `rejected_full`.
  - udisks2 → `rejected_dup`, `rejected_not_present`, `rejected_already_mounted`, `rejected_not_mounted`.
  - xorg → `rejected_screen_full`, `rejected_client_full`, `rejected_unknown_screen`.
- **Verdict:** BUILD.

## Scholar
- 0 collisions against 252 existing headers (keyring / pipewire_pulse already pivoted to daemon-level names).
- **Verdict:** BUILD.

## Engineer
- Fixed-size arrays, zero heap, single-file pairs. Target ~250 LOC + headers, +~120 T() assertions.
- **Verdict:** BUILD.

## Pathfinder
- Progression: v0.30.0 (2828) → v0.31.0 (2926) → v0.32.0 target ~3050 passes / 0 fails.
- **Verdict:** BUILD.

## Outcome
**5-0 BUILD.** Proceed with gnome_keyring / pulseaudio_server / apparmor / fail2ban / tracker / udisks2 / xorg.
