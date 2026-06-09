# Guardian Council — v0.15.0 "Observe"

Theme: the OS gains eyes. X.509 so HTTPS isn't pre-verified by magic, syslog so crashes leave a paper trail, inotify so daemons react to files changing, screenshot so users can share what's on screen, camera so video apps work, A2DP so headphones play music, ICMPv6+ND so IPv6 actually finds the next hop.

## Architect
Seven modules bridging visibility and media. Each fills a known gap. No cross-coupling beyond existing primitives (https_client, bluetooth, ipv6, clock). BUILD.

## Sentinel
- **X.509:** DER bounds-check every length tag; reject length > remaining bytes. No recursion (iterative walk).
- **Syslog:** bound message length (256 bytes), ring drop-oldest on overflow, never allocate.
- **inotify:** watch path length capped (256); reject path with NUL-in-middle. Event ring drop-oldest with `dropped_events` counter.
- **Screenshot:** cap capture dimensions at 16384×16384 (match display_mgr); never write past output buffer.
- **Camera:** frame queue cap 8 per camera; drop-oldest on overflow; format whitelist (MJPEG/YUYV only, no proprietary).
- **A2DP:** volume clamp 0-100; reject stream if target device not paired (calls `amni_bt_is_paired`).
- **ICMPv6:** validate target address not multicast in NS; validate RA hop_limit=255 per RFC 4861 §6.1.2; cap prefix length ≤ 128.

## Scholar
- X.509: RFC 5280 (parse structure), ITU-T X.690 (DER encoding).
- Syslog: RFC 5424 severity levels.
- inotify: Linux inotify(7) semantics, not kqueue (differences documented).
- Screenshot: PPM P6 header format (raw RGB).
- Camera: USB Video Class 1.5 spec — class 0x0E, subclass 0x01 for VideoControl.
- A2DP: Bluetooth A2DP 1.3.2, SBC codec (Sub-Band Codec, the mandatory-support codec).
- ICMPv6: RFC 4443 (ICMPv6 base), RFC 4861 (Neighbor Discovery).

## Engineer
- `x509` — new, no collision. Takes DER bytes, fills `amni_https_cert_t` so https_client pipeline is now buildable for real.
- `syslog` — new. klog is in-memory volatile; syslog adds severity + facility + persistence hooks (storage-ready, but actual disk write deferred).
- `inotify` — new. Separate from notification.c (that's user-notifications, not filesystem-watch).
- `screenshot` — new. Reads from compositor or framebuffer; outputs buffer caller provides.
- `camera` — new. Registry pattern like display_mgr.
- `a2dp` — new. Thin wrapper atop bluetooth.c pairing state.
- `icmpv6` — new. Builds on ipv6.c. Adds the "actually find neighbors" layer.

No collisions, no bloat. Each .c ≤150 lines.

## Pathfinder
Caps: X.509 max cert size 8KB; syslog ring 256 entries × 256B; inotify 64 watches × 128 events; camera 4 devices × 8 frames × 4MB/frame; A2DP 4 streams; ICMPv6 standalone (does not replace ipv6 neighbor cache — integrates with it).

## Verdict
**5-0 BUILD.** Order: x509 → syslog → inotify → screenshot → camera → a2dp → icmpv6 → ceremony.
