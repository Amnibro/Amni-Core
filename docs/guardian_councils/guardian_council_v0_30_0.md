# Guardian Council — v0.30.0 "Reach"

Convened 2026-04-19 for autonomous /loop tick. Candidate pre-check: avahi / cupsd / rygel / dropbear / thermald / sms / ppd all clear against 214 existing headers. (mdns.h, printing.h, ssh.h, power_profile.h pre-existed but are protocol / static-model layers; new modules are distinct daemons.)

## Candidates
avahi, cupsd, rygel, dropbear, thermald, sms, ppd

## Architect
v0.29.0 settled *who* the user is; v0.30.0 answers *how the machine reaches out*: publishing mDNS services (avahi), accepting print jobs (cupsd), sharing media to DLNA (rygel), serving shell over tiny SSH (dropbear), surviving heat (thermald), sending SMS (sms), and switching power profiles mid-flight (ppd). Clean daemon slice. **BUILD.**

## Sentinel
- **avahi**: duplicate service name+type; bad port (0); txt record size cap.
- **cupsd**: duplicate queue; print to disabled queue; empty job file.
- **rygel**: duplicate media_id; bad mime kind; share with empty path.
- **dropbear**: duplicate session; auth ≠ {password, pubkey}; exec when not authed.
- **thermald**: duplicate zone; temp above fail threshold; cooling ≠ {passive, active, shutdown}.
- **sms**: duplicate outbox id; body > cap; dest not E.164 prefix '+'.
- **ppd**: profile ∉ {power_saver, balanced, performance}; switch with same profile (no-op success, not rejected).
All typed rejection counters. **BUILD.**

## Scholar
- **avahi** — service {name, type='_http._tcp', port, txt}; name conflict on (name, type, port).
- **cupsd** — queue {name, device_uri, enabled, accepting} + job {id, state ∈ pending/processing/completed/aborted}.
- **rygel** — media {id, title, mime_kind ∈ audio/video/image, path, size}.
- **dropbear** — session {user, addr, auth_method, authed, channel_count}.
- **thermald** — zone {name, temp_c, trip_passive, trip_active, trip_shutdown, active_cooling}.
- **sms** — message {id, to E.164, body, state ∈ pending/sent/failed}.
- **ppd** — current_profile + history count per profile; switch on demand + on_ac/on_battery default.

Historically accurate. **BUILD.**

## Engineer
Caps: avahi 16 services; cupsd 4 queues × 8 jobs each; rygel 16 media; dropbear 8 sessions; thermald 8 zones; sms 16 outbox; ppd singleton with 3 profiles counter. Fixed-size, zero heap. **BUILD.**

## Pathfinder
Build order: avahi, cupsd, rygel, dropbear, thermald, sms, ppd. ~120 new T() calls projected. Target: 2714 + ~120 ≈ 2834, 0 fails. **BUILD.**

## Verdict: 5-0 BUILD.
