# Guardian Council — v0.22.0 "Connect"

## Convened 2026-04-19 for /loop autonomous iteration

### Architect
Seven modules sit at the "how does the OS reach outside itself" boundary: software_center (install/remove UI state), package_repo (apt-style index), color_mgmt (ICC profiles), geolocation (lat/lon service), accessibility (a11y toggle set), mta (mail queue), mtp (mobile device bridge). Each is a freedesktop/POSIX contract already known to the rest of Core — clean to add. Verdict: **BUILD**.

### Sentinel
Sentinel rules per module:
- **software_center**: install refuses already-installed package; remove refuses not-installed; upgrade refuses when current ≥ candidate.
- **package_repo**: add_package rejects duplicate (name, version); search is case-insensitive substring.
- **color_mgmt**: set_profile refuses unregistered profile id; one profile active per display; gamma clamped [0.1, 5.0].
- **geolocation**: update refuses lat ∉ [-90, 90] or lon ∉ [-180, 180]; accuracy_m ≥ 0.
- **accessibility**: toggle refuses unknown feature id; zoom clamped [1.0, 8.0].
- **mta**: enqueue refuses empty from/to; send_next refuses when queue empty; retry cap = 3 → dead-letter.
- **mtp**: attach refuses duplicate device_id; transfer refuses when device not attached; cancel marks transfer CANCELLED.

### Scholar
- freedesktop PackageKit / apt — software management
- ICC v4 profile spec — color management
- GeoClue2 — geolocation bus
- AT-SPI + orca — accessibility
- SMTP/postfix queue — MTA
- libmtp / PTP — mobile device protocol

### Engineer
Caps: 32 packages (software_center), 64 repo entries, 8 displays × 4 profiles, 1 geoloc state, 8 a11y features, 32 mail queue, 4 MTP devices × 16 transfers. All fixed-size arrays, zero heap, pattern matches prior 21 versions.

### Pathfinder
All seven are orthogonal — no shared state between them. Build order: package_repo → software_center (depends on repo semantics), color_mgmt, geolocation, accessibility, mta, mtp. Tests ~55 new T() calls.

## Verdict: **5-0 BUILD**
