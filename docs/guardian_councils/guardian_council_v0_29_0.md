# Guardian Council — v0.29.0 "Identity"

Convened 2026-04-19 for autonomous /loop tick. First-round candidates (polkit, gnome-keyring) collided with pre-existing `polkit_authz.h` / `keyring.h`. Replacement candidates cleared: 0 collisions across 207 headers.

## Candidates
accountsservice, upower, modem_manager, iwd, networkmanager, bolt, colord

## Architect
v0.28.0 surfaced the user-facing session; v0.29.0 answers *who is the user, and how is the machine reaching out*. Seven daemons: accountsservice (who), upower (how powered), modem_manager (how dials), iwd (how wifis), networkmanager (how connects), bolt (how authorizes thunderbolt), colord (how color-profiles). All distinct from pre-existing account/battery/power/power_profile/wifi/bluetooth/network_driver. **BUILD.**

## Sentinel
- **accountsservice**: duplicate uid; language code length; empty username.
- **upower**: device type ∉ {ac, battery, ups, mouse, keyboard, phone}; state ∉ {unknown, charging, discharging, empty, full}.
- **modem_manager**: duplicate device_id; bad technology enum; sim_locked operation refused.
- **iwd**: duplicate ssid; security ∉ {open, psk, eap}; connect refused if not scanned.
- **networkmanager**: duplicate uuid; connection type ∉ {ethernet, wifi, vpn, bridge}; activate refused on inactive device.
- **bolt**: duplicate uuid; policy ∉ {auto, manual, none}; authorize refused on non-enrolled.
- **colord**: duplicate colorspace ∉ {rgb, cmyk, gray, xyz}; profile bind refused if device unregistered.
All typed counters. **BUILD.**

## Scholar
- **accountsservice** — org.freedesktop.Accounts semantics: user_id + language + session + icon.
- **upower** — org.freedesktop.UPower v1.0: device_type + state + percentage 0..100 + is_present.
- **modem_manager** — ModemManager1 interface: technology {2G, 3G, 4G, 5G} + signal_dbm + sim_locked.
- **iwd** — iwd station state: scanned flag as prereq for connect; security derived per AP.
- **networkmanager** — nmcli connection: uuid + type + autoconnect + active flag.
- **bolt** — boltd thunderbolt daemon: uuid + vendor + policy + authorized.
- **colord** — colord D-Bus: device + default profile + colorspace + kind {display, printer, scanner, webcam}.
All historically accurate. **BUILD.**

## Engineer
Caps: accountsservice 16 users; upower 8 devices; modem_manager 4 modems; iwd 8 scanned APs + single connected state; networkmanager 16 connection profiles; bolt 8 thunderbolt devices; colord 8 color devices × 8 profiles per device. Fixed-size, zero heap. **BUILD.**

## Pathfinder
Build order: accountsservice, upower, modem_manager, iwd, networkmanager, bolt, colord. ~115 new T() calls projected. Target: 2592 + ~115 ≈ 2707 passes, 0 fails. **BUILD.**

## Verdict: 5-0 BUILD.
