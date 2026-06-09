---
task: v0.33.0 — Greet
date: 2026-04-19
verdict: 5-0 BUILD
---

# Guardian Council — v0.33.0 "Greet"

## Proposal
Seven login/resolve/identity/hardware daemons: **gdm**, **nscd**, **polkitd**, **geoclue**, **usbredir**, **fprintd**, **piper**.

## Architect
- Distinct from prior layers:
  - `gdm` — GNOME display manager (distinct from `logind.h` session table and `xorg.h` server).
  - `nscd` — nsswitch caching daemon (distinct from `resolved.h` DNS resolver).
  - `polkitd` vs. existing `polkit_authz.h` — daemon process wrapper with rule/action ledger, distinct from raw authz check.
  - `geoclue` vs. existing `geolocation.h` — daemon with multiple providers (NETWORK, GPS, WIFI, IP), distinct from coordinate record.
  - `usbredir` — USB-over-network redirector, distinct from `usb_driver.h`.
  - `fprintd` — fingerprint enroll/verify daemon.
  - `piper` — HID programmable shortcut table (mouse/keyboard buttons).
- **Verdict:** BUILD.

## Sentinel
- Typed rejection per module:
  - gdm → `rejected_bad_state`, `rejected_unknown_session`, `rejected_full`, `rejected_no_greeter`.
  - nscd → `rejected_bad_db`, `rejected_full`, `rejected_empty_key`.
  - polkitd → `rejected_bad_action`, `rejected_dup_rule`, `rejected_not_authed`, `rejected_full`.
  - geoclue → `rejected_bad_provider`, `rejected_bad_accuracy`, `rejected_no_client`, `rejected_full`.
  - usbredir → `rejected_dup_port`, `rejected_not_connected`, `rejected_full`.
  - fprintd → `rejected_bad_finger`, `rejected_dup_enroll`, `rejected_not_enrolled`, `rejected_full`.
  - piper → `rejected_dup_button`, `rejected_bad_button`, `rejected_empty_action`, `rejected_full`.
- **Verdict:** BUILD.

## Scholar
- 0 collisions against 259 existing headers. Daemon-level names chosen to coexist with protocol/policy-level modules.
- **Verdict:** BUILD.

## Engineer
- Fixed-size arrays, zero heap. Target +~120 T() assertions.
- **Verdict:** BUILD.

## Pathfinder
- Progression: v0.32.0 (3033) → v0.33.0 target ~3150 passes / 0 fails.
- **Verdict:** BUILD.

## Outcome
**5-0 BUILD.** Proceed with gdm / nscd / polkitd / geoclue / usbredir / fprintd / piper.
