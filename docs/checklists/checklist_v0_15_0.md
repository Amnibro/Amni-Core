# v0.15.0 "Observe" — Checklist

Theme: observability + media. What does the OS see, and what does the user see of the OS?

## Modules
- [ ] **X.509 parser** (`x509.h` + `x509.c`) — DER walk, extract CN/SAN/serial/not_before/not_after, feed `amni_https_cert_t`.
- [ ] **Syslog/journal** (`syslog.h` + `syslog.c`) — ring-buffered persistent log, 8 severities (EMERG..DEBUG), facility filter, timestamped entries, search-by-facility/severity.
- [ ] **inotify** (`inotify.h` + `inotify.c`) — file-watch API, 64 watches, 128-event ring, events CREATE/MODIFY/DELETE/RENAME/ATTRIB.
- [ ] **Screenshot** (`screenshot.h` + `screenshot.c`) — frame capture from compositor, region support, RGBA → PPM/raw.
- [ ] **Camera/UVC** (`camera.h` + `camera.c`) — UVC device registry, 4 cameras, frame queue, format enumeration (MJPEG/YUYV).
- [ ] **A2DP** (`a2dp.h` + `a2dp.c`) — Bluetooth audio profile, stream to paired device, SBC codec descriptor, volume.
- [ ] **ICMPv6 + ND** (`icmpv6.h` + `icmpv6.c`) — NS/NA/RS/RA packets, neighbor solicit flow, router advertisement parse for SLAAC prefix.

## Ceremony
- [ ] Backup as `.v0.14.0.bak`
- [ ] Makefile +7 sources
- [ ] test_kernel.c: 7 test functions (~70 assertions)
- [ ] arch-map §3.7 +7 entries
- [ ] changelog v0.15.0 section
- [ ] Target 1409 + ~70 = ~1479 passed, 0 failed
