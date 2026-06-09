# Guardian Council — v0.12.0 "Daily Driver"

**Date:** 2026-04-18
**User directive:** "next!" — continuing breadth toward shippable Linux/Windows replacement.
**Theme:** the tail of features any user notices missing the moment they actually try to live in the OS.

## Proposed scope (8 modules)

1. **audio_mixer** — multi-stream PCM mixing, per-stream + master volume, sample-rate negotiation
2. **terminal** — VT100/xterm escape parser, character grid, scrollback ring
3. **notification** — toast/banner queue, priority, dismissal, expiry, per-app rate limit
4. **settings** — typed key/value store, namespace registry, get/set/watch
5. **power_profile** — battery/balanced/performance profiles, per-profile CPU/GPU/screen params
6. **theme** — palette + dark/light/accent switching, named color tokens
7. **timezone** — tz records + UTC offset + DST rules, IANA name lookup
8. **ipv6** — RFC 4291 address parser, RFC 8200 header build/parse, neighbor cache

## Guardian votes

### 🏛️ Architect — BUILD with shape directive
The eight modules cluster cleanly into three concerns: **media** (audio_mixer, terminal, theme), **system policy** (settings, power_profile, timezone), **networking** (ipv6). All slot under existing arch-map §3.7 — no new top-level subsystem needed. Settings should sit *under* the upcoming registry/persist layer (deferred to v0.13.0); for v0.12.0 keep it in-memory with a callback hook so persistence can attach later without API churn.

### 🛡️ Sentinel — BUILD with hardening
- **audio_mixer**: clamp every per-sample mix to [-32768, 32767] BEFORE writing — silent saturation hides ear-bleeding clipping bugs and platform damage.
- **terminal**: bound CSI parameter parsing to N digits (default 4); refuse escape sequences > 32 bytes — terminals are a known DoS surface (CVE-2017-12424, CVE-2003-0063 family).
- **notification**: reject empty title; rate-limit at 10/sec per source; drop oldest on overflow with a counter (Sentinel: accountable drops).
- **settings**: type tag must be checked on every get — typed-store APIs that return "the value, hopefully the right type" cause silent corruption downstream.
- **ipv6**: parser MUST reject double `::` (RFC 4291 §2.2 invariant) and reject embedded IPv4 with non-zero high 80 bits.

### 📚 Scholar — BUILD with citation
- terminal: cite ECMA-48 (CSI sequences) and xterm ctlseqs.
- ipv6: cite RFC 4291 (addressing) + RFC 8200 (header) + RFC 4861 (neighbor discovery).
- timezone: cite IANA tz database format.
- notification: model on Freedesktop notification spec for cross-app compat.

### 🛠️ Engineer — BUILD with reuse
- terminal cell struct should reuse `amni_font_glyph_t`'s codepoint type (uint32_t) — no new typedef.
- theme palette should expose colors via `amni_color_t` (ARGB uint32_t) so widget/wm/desktop all consume one type — define it in `theme.h` and let widget/wm pick it up next cycle (don't refactor yet).
- audio_mixer should consume from `amni_block_dev_t`-style ring on output side so HDA driver doesn't get a special API.
- timezone offset should be int32_t seconds (matches POSIX `tm_gmtoff`).

### 🧭 Pathfinder — BUILD, scope-trimmed
- Ship 6-8 hardcoded timezones (UTC, America/New_York, America/Los_Angeles, Europe/London, Europe/Berlin, Asia/Tokyo, Asia/Shanghai, Australia/Sydney). Full IANA DB is 600+ zones — defer loader to v0.13.0.
- Power profile: 3 profiles only (BATTERY_SAVER, BALANCED, PERFORMANCE). Custom profiles defer.
- Theme: 3 default themes (LIGHT, DARK, AMNI — keep brand identity hook).
- IPv6: address + header + neighbor cache only. ICMPv6 (RA/NA/RS/NS), DHCPv6, multicast routing — all defer.

## Verdict: 5-0 BUILD

Order of construction:
1. **theme.h** first — defines `amni_color_t` that audio (none) / terminal (cell color) / notification (priority color) all want.
2. **settings** — used by power_profile + theme to hold active selection.
3. **audio_mixer** — independent, no deps.
4. **terminal** — depends on font.h types.
5. **notification** — depends on widget event model.
6. **power_profile** — depends on settings.
7. **timezone** — depends on locale.h date format hook.
8. **ipv6** — independent, parallel to existing IPv4 stack.

## Ceremony plan

- Backups → `.v0.11.0.bak` for Makefile, test_kernel.c, architecture-map.md, changelog.md.
- Compile-check via Scoop LLVM clang at `C:\Users\antho\scoop\apps\llvm\22.1.3\bin\clang.exe` (no WSL).
- Full link + execute → expect ~1216 + ~50 new = ~1266 passed.
- Update arch-map §3.7 (8 new bullets), changelog v0.12.0 with citations.
