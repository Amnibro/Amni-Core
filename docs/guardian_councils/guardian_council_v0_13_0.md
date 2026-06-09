# Guardian Council: v0.13.0 "Connected"

**Convened:** 2026-04-19
**Question:** What's the right shape for the v0.13.0 "Connected" layer — WiFi, Bluetooth, USB hotplug, multi-monitor display manager, HTTPS client?

---

## Architect
**Verdict: BUILD**

The v0.11/0.12 layers assumed a desktop sitting in front of a stationary wired machine. For a Linux/Windows replacement, the moment someone closes a laptop lid and walks to a coffee shop, we need: (a) WiFi to re-associate, (b) Bluetooth for peripherals, (c) USB hotplug to detect the phone they just plugged in, (d) a display manager to drive the external monitor they connect later, (e) HTTPS because the existing HTTP+TLS pair isn't composed into a real client.

Proposed module order:
1. **wifi** — scan / associate / connection state — depends on nothing new (uses existing network_driver.c as underlying NIC).
2. **bluetooth** — BLE GATT, pairing, device registry — no deps on anything else in this batch.
3. **usb_hotplug** — event queue + class-driver routing — sits above usb_driver.h but does NOT replace it (usb_driver is the low-level bus, usb_hotplug is the lifecycle manager).
4. **display_mgr** — multi-monitor arrangement — reads existing scanout.c / gfx.c.
5. **https_client** — wraps TLS + HTTP — single facade module, no new sockets.

Each module follows the ctx + init + counters pattern established in v0.10..v0.12.

---

## Sentinel
**Verdict: BUILD with hardenings**

Network and radio surfaces are the highest-risk attack vectors in the kernel. Hardenings I require:

- **WiFi:** Cap SSID at 32 bytes (802.11 max), reject any SSID byte < 0x20 that isn't in {0x00 for hidden}, cap PSK at 64 bytes (WPA2 max), enforce monotonic `last_scan_ms` (reject probe responses older than last scan). Association must validate BSSID format (MAC not multicast). Failed-auth counter per SSID — 5 in 60s triggers backoff.
- **Bluetooth:** Pairing keys must be random-generated, not derived from device name. Reject GATT writes to unknown handles (increment `gatt_rejects`). Device list cap (32); drop-oldest-not-paired on overflow.
- **USB hotplug:** Reject devices that claim class 0xFF (vendor-specific) unless explicitly whitelisted — these are where BadUSB attacks hide. Rate-limit enumeration to 4/sec to prevent descriptor-flood denial-of-service.
- **Display mgr:** Sanity-check display EDID dimensions (0 < w <= 16384, 0 < h <= 16384, refresh 20..480 Hz). Reject invalid arrangements (overlapping zero-area, non-connected primary).
- **HTTPS:** Cert-chain verification must be MANDATORY — no `VERIFY_NONE` flag. Reject certs with CN mismatch or expired `not_after` (we have a clock). Session resumption ticket must be bound to the exact SNI hostname.

If any of these get cut for "later", I switch to ABSTAIN.

---

## Scholar
**Verdict: BUILD**

Spec citations for each module:

- **WiFi:** IEEE 802.11 (2020) — frame formats, 4-way handshake reference only (we're stub-level, not implementing crypto here). 802.11i for WPA2, 802.11w for management-frame protection.
- **Bluetooth:** Bluetooth Core Spec 5.3, Vol 3 Part F (GATT), Part G (Generic Attribute Profile). Use ATT handle + UUID model.
- **USB hotplug:** USB 3.2 spec §9 (device framework) for descriptor types DEVICE=0x01, CONFIGURATION=0x02, INTERFACE=0x04, ENDPOINT=0x05. Hotplug events should match libusb's semantics: ARRIVED / LEFT / DEVICE_ERROR.
- **Display mgr:** EDID 1.4 (VESA) for monitor descriptor; EDID has an 8-byte header `00 FF FF FF FF FF FF 00` we should validate. Display arrangement follows RandR 1.5 conceptual model (primary + offsets).
- **HTTPS:** RFC 7230 (HTTP/1.1), RFC 2818 (HTTPS), RFC 6066 (TLS SNI), RFC 5280 (X.509 validation).

No spec conflicts with other v0.12 modules.

---

## Engineer
**Verdict: BUILD**

Integration with existing tree:

- **WiFi** sits alongside `network_driver.c` — they're different layers. network_driver = Ethernet-style NIC abstraction; wifi = 802.11 PHY + association. WiFi ctx should expose its acquired IPv4/IPv6 via existing dhcp.c once associated (so `amni_wifi_associate` bound → `amni_dhcp_start` kicked).
- **Bluetooth** is fully orthogonal to existing networking — no cross-deps.
- **USB hotplug** must NOT collide with usb_driver.h's `amni_usb_*` symbols. Prefix mine `amni_usb_hotplug_*` or split clearly. Check at first compile.
- **Display mgr** depends on existing `scanout.c` for framebuffer sizing — display_mgr should be a *coordinator* that tells scanout which regions to blit where, not a scanout replacement.
- **HTTPS client** is a thin facade: `amni_https_request(host, path, method, body, out)` internally calls `amni_tls_hello` → `amni_http_build_request` → `amni_tls_write` → parse. No new socket type.

I want each module's test function to include one "negative path" assertion (e.g., `https_request` with invalid cert returns error, `wifi_associate` with empty SSID fails, `usb_hotplug` rejects class 0xFF).

---

## Pathfinder
**Verdict: BUILD, scope capped**

v0.11 + v0.12 taught us not to ship 12 modules in a pass. For v0.13, 5 is the max. Scope cuts:

- **WiFi:** scan + associate + disconnect + 1 security type (WPA2-PSK). No WPA3, no enterprise (EAP), no mesh, no probe-request crafting. 16 scan results max, 4 saved networks max.
- **Bluetooth:** BLE only (classic BR/EDR skipped). 16 discovered devices, 8 paired devices, 32 GATT handles. Pairing = just-works + passkey only, no OOB.
- **USB hotplug:** event queue only, no actual enumeration (that's usb_driver's job). 64 event slots, 16 class-handler registrations.
- **Display mgr:** 4 displays max, layout is `left/right/above/below/mirror`. Per-display: resolution, refresh, DPI, primary flag. No rotation this pass.
- **HTTPS client:** GET + POST only (no PUT/DELETE/PATCH — add later). Max 32 concurrent connections, max 256KB response body, 16 retained cert pins.

If we stay at this cap, I predict 50–70 new test assertions — in line with v0.12's 82.

---

## Majority Verdict
**5-0 BUILD** with:
- Sentinel's hardenings mandatory (no "skip TLS verify" flag, 802.11 length caps, USB class 0xFF reject, EDID sanity).
- Engineer's naming discipline (`amni_usb_hotplug_*`, HTTPS as facade not parallel stack).
- Pathfinder's scope cap (5 modules, no more).
- Scholar's spec citations anchored in the changelog.

**Order of construction:** wifi → bluetooth → usb_hotplug → display_mgr → https_client → ceremony.
