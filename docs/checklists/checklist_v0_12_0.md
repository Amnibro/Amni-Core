# Checklist v0.12.0 "Daily Driver"

## Guardian Council
- [x] Convene 5 guardians (Architect, Sentinel, Scholar, Engineer, Pathfinder)
- [x] Record majority verdict (5-0 BUILD)
- [x] Write `docs/guardian_councils/guardian_council_v0_12_0.md`

## Backups
- [x] `backups/Makefile.v0.11.0.bak`
- [x] `backups/architecture-map.md.v0.11.0.bak`
- [x] `backups/changelog.md.v0.11.0.bak`
- [x] `backups/test_kernel.c.v0.11.0.bak`

## Modules (order: theme -> settings -> crash -> terminal -> notification -> power -> timezone -> ipv6)
- [x] Theme engine (`amni_theme_*`) - 3 themes (Light, Dark, Amni), 10 token slots, ARGB colors
- [x] Settings store (`amni_settings_*`) - typed (bool/int/uint/str/color), 256 entries, 32 prefix watchers
- [x] Crash reporter (`amni_crash_*`) - 64-record ring, 7 signals, stack capture, ack
- [x] Terminal emulator (`amni_term_*`) - 80x25, 200 scrollback, VT100 CSI (bounded params)
- [x] Notification bus (`amni_notif_*`) - priority, TTL expiry, 10/sec per-source rate limit
- [x] Power profile (`amni_power_*`) - 3 profiles, auto-switch on AC/battery
- [x] Timezone DB (`amni_tz_*`) - 8 IANA zones, DST by nth-weekday rule, Zeller DOW
- [x] IPv6 stack (`amni_ipv6_*`) - parser (reject double ::), formatter, 40-byte header, neighbor cache

## Integration
- [x] Makefile adds 8 sources
- [x] test_kernel.c adds 82 assertions across 8 modules
- [x] arch-map section 3.7 updated with all 8 module entries
- [x] changelog gets v0.12.0 entry

## Compile + Run
- [x] clang builds test_kernel.exe with -Wl,/STACK:33554432 (111 CORE_SRCS)
- [x] test_kernel.exe runs: **1298 passed, 0 failed**

## Collision Fixes (discovered during build)
- `amni_theme_t` -> `amni_theme_pkg_t` (collided with desktop.h flat-color struct)
- `amni_power_ctx_t` -> `amni_power_profile_ctx_t` (collided with power.h ACPI manager)
- `amni_power_*` functions -> `amni_power_profile_*` (name collision with power.h)
- `AMNI_POWER_SOURCE_{AC,BATTERY}` -> `AMNI_POWER_PROFILE_SRC_{AC,BATTERY}` (macro collision with power.h enum)
- `amni_datetime_t` -> `amni_tz_datetime_t` (collided with clock.h)
- IPv6 formatter rewritten: canonical `::` compression was emitting `:::` on all-zero input
